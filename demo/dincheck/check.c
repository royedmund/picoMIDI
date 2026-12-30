// Portable host adapter for the actual MCU clip scheduler and DIN serializer.
#include <assert.h>
#include "music_clip.h"
typedef uint8_t U;
U wire[256];int count;
static void send(U *p,int n){assert(count+n<=256);memcpy(wire+count,p,n);count+=n;}
static int cursor;
#define uart_is_readable(port) (cursor<count)
#define uart_getc(port) wire[cursor++]
#include "din_serial.inc"
static music_clip m;
static unsigned now;
void reset(void){cursor=0;mc_reset(&m);count=0;}
int load(U *data){count=0;return mc_load(&m,0,data);}
int play(int gen){return mc_arm(&m,gen);}
void tick(int ms){now+=ms;mc_tick(&m,now,din_send);}
void stop(void){if(mc_busy(&m)){atomic_store(&m.cancel,true);tick(1);}}
int state(void){return atomic_load(&m.state);}
#include "midi_rx.h"
int position(void){return atomic_load(&m.position);}
void pollrx(U *out,int mode){
    static midi_rx_queue q;
    uint16_t n=0;
    U packet[64];
    if(mode==1)cursor=count;
    if(mode==2&&cursor<count)wire[1]=61;
    if(mode==3&&count>6)count=6;
    if(din_receive(packet,&n))rx_ingest(&q,now,packet,n);
    rx_reply(&q,9,true,out);
}
