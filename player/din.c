#include <string.h>
#include "pico/stdlib.h"
#include "hardware/pio.h"
#include "thru.pio.h"
#include "din_wire.h"
#include "din_io.h"
#include "sd_player.h"
#include <stdatomic.h>
static _Atomic unsigned tx_count;
static unsigned din_read(void){return uart_get_hw(uart1)->dr;}
static void din_byte(uint8_t b){midiWriteByte(b);tx_count++;}
static uint32_t now_ms(void){return to_ms_since_boot(get_absolute_time());}
#include "ff.h"
static bool read_cfg(const char *path,char *buf,unsigned capacity){
    FIL file;
    if(f_open(&file,path,FA_READ)!=FR_OK)return false;
    UINT got=0;
    bool ok=f_size(&file)<capacity && f_read(&file,buf,capacity-1,&got)==FR_OK && got==f_size(&file);
    f_close(&file);
    return ok && got>0 && !memchr(buf,0,got);
}
#include "engine.c"

static int sm=-1;
static bool bypass;
#include "gm.inc"
void din_init(void){
    uart_init(uart1,31250);
    uart_set_format(uart1,8,1,UART_PARITY_NONE);
    uart_set_hw_flow(uart1,false,false);
    gpio_set_function(4,GPIO_FUNC_UART);
    gpio_set_function(5,GPIO_FUNC_UART);
    gpio_init(8); gpio_put(8,1); gpio_set_dir(8,true);
    if(pio_can_add_program(pio0,&din_thru_program)) sm=pio_claim_unused_sm(pio0,false);
    if(sm>=0){
        unsigned off=pio_add_program(pio0,&din_thru_program);
        pio_sm_config cfg=din_thru_program_get_default_config(off);
        sm_config_set_jmp_pin(&cfg,5);
        sm_config_set_set_pins(&cfg,8,1);
        pio_sm_init(pio0,sm,off,&cfg);
        pio_sm_set_consecutive_pindirs(pio0,sm,8,1,true);
        pio_sm_set_enabled(pio0,sm,true);
    }
}
/* Called on the playback core. Profile changes are gated until DIN_DONE. */
bool din_event(U s,U a,U b){
    if(gm_stream){gm_note(s,a,b);return true;}
    if(bypass) return din_send(s>>4,s,a,b,false);
    channel(s,a,b); return true;
}
bool din_passthrough(void){return bypass;}
void din_legacy(void){gm_end();bypass=true;}
void din_poll(void){
    gm_poll();
    if(scanning || live){
        for(int j=0;j<32 && midiAvailable();j++) receive(uart_getc(uart1));
        tick();
    }
}
void din_control(int c,int busy){
    if(session)gm_end();
    static unsigned index;
    static bool pending;
    if(busy){
        if(c=='X'||c==27) mp_stop();
        if(c=='V'||c=='N'||c=='K') key(c);
        return;
    }
    if(playing){
        dirty=1;
        strcpy(notice,mp_state()==MP_ERROR?"PLAYBACK ERROR":"STOPPED");
    }
    playing=0;
    if(pending){
        if(c=='X'||c==27){
            mp_stop();pending=false;strcpy(notice,"CANCELLED");dirty=1;
        }else{
            if(mp_state()==MP_LOADING)return;
            pending=false;dirty=1;
            if(!mp_start()){strcpy(notice,"LOAD FAILED");return;}
            bypass=false;playing=1;strcpy(notice,"X STOP BEFORE CHANGING ROUTES");
            return;
        }
    }
    if(c=='B'||c=='P'){
        stop();
        U info[40];
        if(c=='B'||!index){
            mp_directory_refresh(); mp_directory_reply(0,info);
            index=info[5]?index%info[5]+1:0;
        }
        title[0]=0;
        if(!index){strcpy(notice,"NO MIDI FILES IN /MIDI");return;}
        mp_directory_reply(index,info);
        snprintf(title,sizeof title,"%.24s",(char*)info+8);
        strcpy(notice,"P PLAY SELECTED SONG");
        if(c=='P'){
            int i=0;while(i<16&&route(i)<0)i++;
            if(i==16){strcpy(notice,"S SCAN OR M ENABLE OUTPUT FIRST");return;}
            if(!mp_select_entry(index)){index=0;strcpy(notice,"B REFRESH DIRECTORY");return;}
            mp_load();
            if(mp_state()==MP_LOADING){
                pending=true;strcpy(notice,"CHECKING MIDI STREAM - X CANCEL");return;
            }
            if(!mp_start()){strcpy(notice,"LOAD FAILED");return;}
            bypass=false; playing=1; strcpy(notice,"X STOP BEFORE CHANGING ROUTES");
        }
    } else {
        if(c=='S'||c=='L') while(midiAvailable()) (void)uart_getc(uart1);
        if(c) key(c==27?'X':c);
        if(c=='T'){
            if(sm<0){thru=0;strcpy(notice,"NO FREE PIO FOR THRU");}
            gpio_set_function(8,thru?GPIO_FUNC_PIO0:GPIO_FUNC_SIO);
        }
    }
}
bool din_playing(void){return playing;}
void din_row(unsigned row,U *out){
    if(dirty)draw();
    memset(out,32,40);
    memcpy(out,screen[row],strlen(screen[row]));
}

#include "din_serial.inc"
