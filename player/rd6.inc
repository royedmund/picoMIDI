// VGAGM drum workstation. No writes to RD-6 pattern memory.
// Only the timer transmits while running. The editor and SD are stopped-only.
static const U rd_note[]={36,40,45,50,46,42,51,39};
static const char *const rd_label[]={"KICK","SNARE","LOW TOM","HI TOM","OPEN HH","CLOSED HH","CYMBAL","CLAP","ACCENT"};
typedef struct {U hit[16],accent[16],length;} RDPattern;
typedef struct {
    U magic[4],seq,bpm,channel,map,first,last;
    RDPattern pattern[32];
    U crc;
} RDBank;
static RDBank rd,rd_tmp;
static RDPattern rd_clip;
static int rd_bank=-1;
static bool rd_open,rd_loaded,rd_external,rd_confirm;
static unsigned rd_voice,rd_edit;
static volatile unsigned rd_slot,rd_step,rd_idle;
static volatile bool rd_run;
static unsigned rd_phase,rd_tick,rd_gate;
static const char *const rd_path[]={"0:/PROFILES/RD6.A","0:/PROFILES/RD6.B"};
static U rd_crc(const RDBank *p){
    U v=0;
    for(unsigned i=0;i<sizeof(*p)-1;i++){
        v^=((const U*)p)[i];
        for(int k=0;k<8;k++)v=(U)((v<<1)^((v&128)?7:0));
    }
    return v;
}
static bool rd_read(int bank,RDBank *p){
    static FIL f;
    UINT n=0;
    if(f_open(&f,rd_path[bank],FA_READ)!=FR_OK)return false;
    bool ok=f_size(&f)==sizeof *p&&f_read(&f,p,sizeof *p,&n)==FR_OK&&n==sizeof *p;
    if(f_close(&f)!=FR_OK||!ok||memcmp(p->magic,"RD61",4)||p->crc!=rd_crc(p)||
       p->channel<1||p->channel>16||p->bpm<40||p->bpm>240||p->first>p->last||
       p->last>31||p->map>1)return false;
    for(int i=0;i<32;i++)if(!p->pattern[i].length||p->pattern[i].length>16)return false;
    return true;
}
static void rd_load(void){
    if(rd_loaded)return;
    rd_loaded=true;
    rd_bank=-1;
    if(rd_read(0,&rd))rd_bank=0;
    if(rd_read(1,&rd_tmp)&&(rd_bank<0||(U)(rd_tmp.seq-rd.seq)<128)){
        rd=rd_tmp;rd_bank=1;
    }
    if(rd_bank<0){
        rd=(RDBank){.magic="RD61",.bpm=120,.channel=10};
        for(int i=0;i<32;i++)rd.pattern[i].length=16;
    }
    rd_slot=rd.first;
    bind_modules();
}
static bool rd_save(void){
    int bank=rd_bank==0?1:0;
    rd.seq++;rd.crc=rd_crc(&rd);
    if(!directory("0:/PROFILES")||!write_file(rd_path[bank],&rd,sizeof rd,false)||
       !rd_read(bank,&rd_tmp)||memcmp(&rd,&rd_tmp,sizeof rd)){rd.seq--;return false;}
    rd_bank=bank;
    return true;
}
static void rd_hits(unsigned mask,unsigned vel){
    for(int i=0;i<8;i++)if(mask&(1u<<i)){
        din_byte((vel?0x90:0x80)|(rd.channel-1));din_byte(rd_note[i]);din_byte(vel);
    }
    rd_gate=vel?mask:0;
}
static void rd_silence(void){
    if(rd_gate)rd_hits(rd_gate,0);
    if(rd_run&&rd_external)din_byte(0xfc);
    rd_run=false;
}
// 24 pulses per quarter note. Keep fractional milliseconds across steps.
static void rd_pulse(void){
    if(rd_external){din_byte(0xf8);return;}
    if(rd_tick==2)rd_hits(rd_gate,0);
    if(rd_tick==0){
        RDPattern *p=&rd.pattern[rd_slot];
        rd_hits(p->hit[rd_step],p->accent[rd_step]?127:85);
    }
    if(++rd_tick==6){
        rd_tick=0;
        if(rd_step+1>=rd.pattern[rd_slot].length){
            rd_step=0;
            rd_slot=rd_slot>=rd.last?rd.first:rd_slot+1;
        }else rd_step++;
    }
}
static void rd_ms(void){
    if(!rd_run)return;
    if(++rd_idle>=2500){rd_silence();return;}
    rd_phase+=rd.bpm*24u;
    if(rd_phase>=60000){rd_phase-=60000;rd_pulse();}
}
#ifdef PICO_ON_DEVICE
#include "hardware/sync.h"
static struct repeating_timer rd_timer;
static bool rd_callback(struct repeating_timer *t){
    (void)t;rd_ms();return true;
}
static bool rd_timer_ready(void){
    static bool set;
    if(!set)set=add_repeating_timer_us(-1000,rd_callback,NULL,&rd_timer);
    return set;
}
#else
static bool rd_timer_ready(void){return true;}
#endif
static void rd_stop(void){
    // Alarm runs on the same core. Disarm transmission before foreground I/O.
    bool stop_clock=rd_run&&rd_external;
    rd_run=false;
    if(rd_gate)rd_hits(rd_gate,0);
    if(stop_clock)din_byte(0xfc);
}
static void rd_start(bool resume){
    if(!rd_timer_ready()){report("TIMER UNAVAILABLE");return;}
    if(!resume){rd_step=rd_tick=rd_phase=0;rd_slot=rd.first;}
    if(rd_external)din_byte(resume?0xfb:0xfa);
    if(!resume||(!rd_tick&&!rd_external))rd_pulse();
    rd_idle=0;rd_run=true;
    report(rd_external?"DIN CLOCK / X STOP":"PICO PATTERN / X STOP");
}
static void rd_key(int c){
    rd_idle=0;
    if(!c)return;
    if(c=='P'&&rd_run)return;
    if(c=='0'||c==27||c=='?'||c==1){
        rd_stop();rd_open=false;rd_confirm=false;report("RD-6 STOPPED");return;
    }
    if(c=='X'){rd_stop();rd_confirm=false;report("STOPPED / R CONTINUE");return;}
    if(rd_run){report("X STOP BEFORE EDITING");return;}
    RDPattern *p=&rd.pattern[rd_slot];
    bool clear=rd_confirm;rd_confirm=false;
    if(c>='1'&&c<='9'){rd_voice=c-'1';return;}
    switch(c){
    case 'J':rd_edit=(rd_edit+15)%16;break;
    case 'K':rd_edit=(rd_edit+1)%16;break;
    case ' ':
        if(rd_voice==8)p->accent[rd_edit]^=1;
        else{
            unsigned bit=1u<<rd_voice;
            p->hit[rd_edit]^=bit;
            if(rd_voice>=4&&(p->hit[rd_edit]&bit))p->hit[rd_edit]&=~(1u<<(rd_voice^1));
        }
        rd_edit=(rd_edit+1)%16;break;
    case 'L':p->length=rd_edit+1;break;
    case 'N':case 'M':
        rd_slot=(rd_slot+(c=='N'?1:31))%32;
        rd.first=rd.last=rd_slot;rd_edit=0;break;
    case 'E':rd.last=(rd.last+1)%32;if(rd.last<rd.first)rd.last=rd.first;break;
    case 'C':rd_clip=*p;report("COPIED / U PASTE");break;
    case 'U':if(rd_clip.length){*p=rd_clip;report("PASTED");}break;
    case 'Z':
        if(clear){*p=(RDPattern){.length=16};report("CLEARED IN RAM");}
        else{rd_confirm=true;report("Z AGAIN TO CLEAR THIS PATTERN");}
        break;
    case 'H':rd.channel=rd.channel%16+1;break;
    case 'D':rd.map^=1;report(rd.map?"SOLO FILE CH10 TO RD-6":"SOLO FILE NORMAL");break;
    case 'T':if(rd_voice<8){rd_hits(1u<<rd_voice,100);rd_hits(rd_gate,0);}break;
    case 'G':rd_external=!rd_external;break;
    case '.':if(rd.bpm<240)rd.bpm++;break;
    case ',':if(rd.bpm>40)rd.bpm--;break;
    case 'W':report(rd_save()?"RD-6 BANK VERIFIED":"SAVE FAILED / CHECK SD");break;
    case 'P':rd_start(false);break;
    case 'R':rd_start(true);break;
    }
    if(!rd_run&&c!='W'&&c!='C'&&c!='T'){rd_step=rd_tick=rd_phase=0;}
}
// Atari shows the editor. The VGA grid uses wider, grouped cells.
static void rd_row(unsigned row,U *out){
    char s[41]={0},wide[81]={0};
    unsigned slot=rd_slot,step=rd_step;
    RDPattern *p=&rd.pattern[slot];
    unsigned colour=7;
    switch(row){
    case 0:strcpy(s," RD-6   0 Back    P Play    X Stop");colour=6;break;
    case 1:snprintf(s,41," %s  CH%02u  %3u BPM  %s",rd_external?"DIN CLOCK":"PICO GRID",rd.channel,rd.bpm,rd_run?"RUN":"STOP");break;
    case 2:snprintf(s,41," PAT %02u  CHAIN %02u-%02u  LENGTH %02u",slot+1,rd.first+1,rd.last+1,p->length);break;
    case 3:strcpy(s,"              123456789ABCDEF0");strcpy(wide,"              01 02 03 04 05 06 07 08 09 10 11 12 13 14 15 16");break;
    case 13:
        memset(s,' ',30);s[14+rd_edit]='^';
        memset(wide,' ',62);wide[14+3*rd_edit]='^';break;
    case 14:snprintf(s,41," EDIT %02u  %s  FILE CH10 %s",rd_edit+1,rd_label[rd_voice],rd.map?"RD6":"GM");break;
    case 15:strcpy(s," 1-9 Voice  J/K Step  SPACE Set/Next");break;
    case 16:strcpy(s," M/N Pattern  E Chain end  L Length");break;
    case 17:strcpy(s," C Copy  U Paste  Z Z Clear  W Save");break;
    case 18:strcpy(s," ,/. BPM  T Hit  H Channel  D File map");break;
    case 19:strcpy(s," G Grid/Clock  R Continue  X Stop");break;
    case 20:snprintf(s,41,"%.40s",message);colour=3;break;
    case 21:strcpy(s," CY/CL share the hardware switch");break;
    case 22:strcpy(s,rd_external?" Pick pattern on RD-6 / MIDI sync":" Grid sends notes only / DIN OUT 1");break;
    case 23:strcpy(s," 0 Return to files    ESC Exit");break;
    default:{
        unsigned v=row-4;
        if(v>=9)break;
        snprintf(s,41,"%c%u %-10s ",v==rd_voice?'>':' ',v+1,rd_label[v]);
        strcpy(wide,s);
        for(unsigned j=0;j<16;j++){
            bool hit=v==8?p->accent[j]:(p->hit[j]&(1u<<v));
            char mark=j>=p->length?'-':hit?'X':'.';
            s[14+j]=mark;
            wide[14+3*j]=wide[15+3*j]=mark=='X'?(char)0xa0:mark;
            wide[16+3*j]=' ';
        }
        colour=v==rd_voice?3:v==8?6:7;
    }}
    if(!wide[0])strcpy(wide,s);
    gm_line(row+1,colour,wide);
    if(!row){
        for(int i=26;i<=28;i++)gm_line(i,7,"");
    }
    memset(out,32,40);memcpy(out,s,strlen(s));
    if(row==4+rd_voice)invert(out);
    // Refresh the VGA playhead on every SIO transaction, not once per screen.
    char head[81];
    memset(head,' ',62);head[62]=0;
    if(rd_run&&!rd_external){
        memcpy(head," PLAY",5);
        head[14+3*step]=head[15+3*step]=(char)0xa0;
    }
    gm_line(25,2,head);
}
