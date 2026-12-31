// Core 0 owns SIO and FatFs. During Studio, core 1 owns USB, MIDI,
// the editor model and scanout updates. See the mailbox below.
#include "studio.h"
#include "clear_font.h"
#include "studio_state.h"
#include "studio_midi.h"
#include "ui_files.h"
#include "../sdk/pd.h"
#ifdef STUDIO_HOST
#include "../tests/studio_host.h"
#else
#include "din.h"
#include "din_wire.h"
#include "pico/stdlib.h"
#include "tusb.h"
#endif
#include <stdarg.h>
#include "din_io.h"
#include "ui_usb.h"
enum {GRID=256,VELOCITY,SLIDER=300};
extern uint32_t *studio_frame(void);
extern uint32_t *studio_switch(bool);
extern unsigned studio_font(unsigned,unsigned);
static unsigned studio_face(unsigned c,unsigned y){
    unsigned a=c+32;
    if((a>=48&&a<=57)||(a>=65&&a<=90)||(a>=97&&a<=122)||strchr("+-./*#><:!_=",a))return clearGlyph(c,y);
    return studio_font(c,y);
}
#include "keypad.h"
#include "keypad.inc"
static Studio *s;
#ifdef STUDIO_HOST
static uint32_t scratch[2400];
static uint32_t *studio_strip(void){return scratch;}
#else
extern uint32_t *studio_strip(void);
#endif
#include <stdatomic.h>
enum {SD_IDLE,SD_LIST,SD_OPEN,SD_COPY,SD_FB_READ,SD_FB_SAVE};
static atomic_uint sd_operation;
static int sd_page;
static const char *sd_result;
static bool sd_ok;

static Song *song(void){return &s->banks[s->bank];}
static Song *other(void){return &s->banks[1-s->bank];}
static bool beat(void){return s->service==PD_BEAT;}
static bool axfb(void){return s->service==PD_FB;}
static bool live(void){return s->service==PD_LIVE;}
// One lane table for editing, SD import, DIN and both displays.
enum { RD_COUNT=8, RD_CH=9 };
static const uint8_t drums[RD_COUNT]={36,39,40,42,45,46,50,51};
static const char *voices[RD_COUNT]={"Bass Drum","Clap","Snare Drum","Closed Hi-Hat","Low Tom","Open Hi-Hat","High Tom","Cymbal"};
static int lane(int pitch){
    for(int i=0;i<RD_COUNT;i++)if(drums[i]==pitch)return i;
    return -1;
}
static bool rd_note(int st,int pitch){
    return (st==0x99||st==0x89)&&lane(pitch)>=0;
}
// A pitch alone never identifies percussion. Keep GM channel messages
// intact, including program changes, pitch bend and controllers.
static bool gm_part(int st){
    return st>=0x80&&st<0xf0&&(st&15)!=RD_CH;
}
// Channel-based editors place new events alongside existing parts.
// Prefer a note track over a separate setup track. Never flatten SMF-1.
static int edit_track(Song *a,int ch){
    if(!a->raw[9])return 0;
    int first=-1;uint64_t occupied=0;
    for(int i=0;i<a->n;i++){
        Event e=a->e[i];
        occupied|=1ull<<e.tr;
        if(e.st>=240||(e.st&15)!=ch)continue;
        if(note(e)&&(!beat()||rd_note(e.st,e.a)))return e.tr;
        if(first<0)first=e.tr;
    }
    if(first>=0)return first;
    int count=be16(a->raw+10);
    for(int k=0;k<count;k++){
        int tr=(ch+k)%count;
        if(!(occupied&(1ull<<tr)))return tr;
    }
    return count-1;
}
static const uint8_t control_id[]={1,7,10,11,71,72,73,74};
static const char *controls[]={"Modulation","Volume","Pan","Expression","Resonance","Release","Attack","Cutoff"};
static const char *titles[]={"MIDIEDIT","MIDIBEAT","MIDILIVE","VGAGUI"};
static const char *title(void){return titles[s->service-PD_EDITOR];}
static int clamp(int n,int a,int b){return n<a?a:n>b?b:n;}
static void message(const char *m){s->msg=m;s->dirty=true;}
static void checkpoint(void){
    s->prior=s->track;
    memcpy(other(),song(),sizeof(Song));s->undo=true;s->changed=true;
}
static void emit(int st,int a,int b){
    // Last line of defence, including shutdown and overload recovery.
    if(beat()&&!gm_part(st)&&!rd_note(st,a)&&!(st==0xb9&&a==123&&!b))return;
    if(!enqueue(s->fifo,&s->head,s->tail,st,a,b)){
        s->playing=s->record=false;s->pending=1;message("DIN overload - stopped");return;
    }
    // GM notes must never index the eight RD-6 meters.
    if(beat()&&gm_part(st)){
        s->backing|=1u<<(st&15);
        return;
    }
    if(s->service==PD_TRACK)return;
    if((st>>4)==9&&b){s->bars[beat()?lane(a):(st&15)]=(b+15)/16;s->lastnote=a;}
    if(live()&&!s->sc&&(st&15)==s->ch&&(st>>4)==11){
        for(int i=0;i<8;i++)if(a==control_id[i]){s->controls[i]=b;s->dirty=true;}
    }
}
// Sustain off and All Notes Off must follow any queued note-ons.
static void mt_stop(void);
static void stop(void){
    if(s->service==PD_TRACK){mt_stop();s->monitoring=false;}
    // A performer can press stop while holding a chord. Close each
    // outstanding voice in the exported file as well as on the DIN output.
    if(s->record){
        Song *a=song();int end=a->n;
        for(int i=0;i<end;i++)if((!beat()||rd_note(a->e[i].st,a->e[i].a))&&note(a->e[i])&&partner(a,i)<0){
            Event e=a->e[i];e.st-=16;e.b=0;e.t=s->play;
            if(insert_event(a,e)<0){message("Full - check held notes");break;}
        }
    }
    s->playing=s->record=false;s->dirty=true;
    if(axfb()){s->fb.sustain=false;memset(s->bars,0,sizeof s->bars);}
    if(beat()){
        emit(0xb9,123,0);
        // Clear sustain and held notes only on backing channels we used.
        // Keep the mask for a retry if the output queue was full.
        for(int ch=0;ch<16;ch++)if(s->backing&(1u<<ch)){
            emit(176+ch,64,0);emit(176+ch,123,0);
        }
        if(!s->pending)s->backing=0;
        return;
    }
    for(int ch=0;ch<16;ch++){emit(176+ch,64,0);emit(176+ch,123,0);}
}
static void start(bool rec){
    if(!s->playing)stop();
    if(rec)checkpoint();
    s->record=rec;s->playing=!rec;s->idx=0;s->play=0;s->tempo=500000;
    s->last=time_us_64();s->remain=0;
    Song *a=song();s->limit=a->end;
    if(a->n&&a->e[a->n-1].t>s->limit)s->limit=a->e[a->n-1].t;
    if(beat()&&s->limit<(unsigned)a->ppq*4)s->limit=a->ppq*4;
    message(rec?"Recording DIN  /  X stop":"Playing  /  X stop");
}
#include "fb01.inc"
static void event_out(Event e){
    if(e.st==255){
        uint8_t *p=song()->raw+256*e.a+e.b;
        if(*p++==81){vlq(&p,song()->raw+MAX_FILE);s->tempo=(p[0]<<16)|(p[1]<<8)|p[2];}
    }else if(beat()&&!gm_part(e.st)&&!rd_note(e.st,e.a)){
        return; // Retain other kit events on disk only.
    }else if(e.st<240&&!(s->mute&(1<<(e.st&15)))){
        if((e.st>>4)==12)s->program[e.st&15]=e.a;
        emit(e.st,e.a,e.b);
    }
}
static void setup_view(void);
static void sc_input(Event);
#include "track_transport.inc"
// Advance in microseconds times PPQN. Carry fractional ticks across calls
// and tempo boundaries. This runs even during the 64-byte SIO reply.
void studio_tick(void){
    if(!s)return;
    // Re-arm interrupt IN while UART0 shifts out PD1. No GUI or SD work here.
    uint64_t usb_now=time_us_64();
    if(usb_now>=s->usb_due){s->usb_due=usb_now+1000;uiPollUSB();}
    if(s->service>=PD_GUI&&!tracking()&&!axfb())return;
    midiDrain(s->fifo,s->head,&s->tail);
    if(s->pending){if(s->head==s->tail){s->pending=0;stop();}return;}
    if(tracking()){mt_tick(usb_now);return;}
    if(axfb()){fb_tick(usb_now);return;}
    uint64_t now=time_us_64();Song *a=song();
    if(s->playing||s->record){
        s->remain+=(now-s->last)*a->ppq;s->last=now;
        while(s->playing&&s->idx<a->n){
            Event e=a->e[s->idx];
            uint64_t wait=(uint64_t)(e.t-s->play)*s->tempo;
            if(wait>s->remain)break;
            s->remain-=wait;s->play=e.t;s->idx++;event_out(e);
        }
        uint64_t next=s->play+s->remain/s->tempo;s->remain%=s->tempo;
        if(next>=0xfffffff){stop();message("Timeline full");return;}
        s->play=next;
        if(s->playing&&s->play>=s->limit&&s->idx==a->n){
            if(s->loop&&s->limit){uint64_t carry=(s->play-s->limit)*(uint64_t)s->tempo+s->remain;start(false);s->remain=carry;}
            else{stop();message("End");}
        }
    }
    uint8_t b[64];uint16_t n=0;
    if(!midiAvailable())return;
    din_receive(b,&n);
    for(int i=0;i<n;i+=4){
        if(b[i]<8||b[i]>14)continue;
        Event e={s->play,b[i+1],b[i+2],b[i+3],0};
        if(beat()&&!rd_note(e.st,e.a))continue;
        if(s->sc){sc_input(e);continue;}
        if(live())e.st=(e.st&240)|s->ch;
        if(!s->playing&&!s->browser){event_out(e);if(live())s->dirty=true;}
        if(s->record){
            e.tr=edit_track(a,e.st&15);
            if(insert_event(a,e)<0){stop();message("Event limit - check take");break;}
            if(e.t>a->end)a->end=e.t;
            s->dirty=true;
        }
    }
}
static int row_pitch(int r){return beat()?drums[r]:s->base+15-r;}
static int find_note(void){
    Song *a=song();
    for(int i=0;i<a->n;i++){
        Event e=a->e[i];
        if(note(e)&&(e.st&15)==s->ch&&e.a==s->pitch&&e.t/s->unit==(unsigned)s->step)return i;
    }
    return -1;
}
static void grid_edit(bool erase){
    Song *a=song();int i=find_note();
    if(i>=0){
        int j=partner(a,i);checkpoint();
        if(j>=0)remove_event(a,j);
        remove_event(a,i);message("Removed");return;
    }
    if(erase)return;
    if(a->n>MAX_EVENTS-2){message("Event limit");return;}
    uint32_t t=s->unit*s->step;
    checkpoint();
    int tr=edit_track(a,s->ch);
    insert_event(a,(Event){t,144+s->ch,s->pitch,s->vel,tr});
    insert_event(a,(Event){t+s->unit*s->duration,128+s->ch,s->pitch,0,tr});
    message("Inserted");
}
static void setup_view(void){
    s->sel=0;s->unit=song()->ppq/4;s->cursor=s->step=0;s->pitch=beat()?36:60;
    s->base=53;s->changed=s->undo=false;s->ch=beat()?RD_CH:0;
    s->mute=0;s->play=0;s->browser=false;s->confirm=0;
    memset(s->program,0,sizeof s->program);
    for(int i=song()->n-1;i>=0;i--){
        Event e=song()->e[i];if((e.st>>4)==12)s->program[e.st&15]=e.a;
        if(!beat()&&note(e)){s->ch=e.st&15;s->pitch=e.a;s->base=clamp(e.a-7,0,112);}
    }
}
// Core 1 hands the model to core 0 while transport is stopped. Core 0
// only services this after ACK, never during an incoming command frame.
static void sd_service(void){
    unsigned op=atomic_load(&sd_operation);
    if(op==SD_IDLE)return;
    if(op==SD_FB_READ||op==SD_FB_SAVE)sd_ok=fb_profile(op==SD_FB_SAVE);
    if(op==SD_LIST)sd_ok=browse(&s->files,sd_page);
    if(op==SD_OPEN)sd_ok=load_song(&s->files,other());
    if(op==SD_COPY){
        Song *a=song();uint8_t *out=other()->raw;
        if(!tracking()&&!a->raw[9])sd_result=save_song(&s->files,a,other(),s->name);
        else{
            int n=tracking()?mt_encode(a,out):encode_tracks(a,out,be16(a->raw+10),0);
            sd_result=save_encoded(&s->files,other(),n,s->name);
        }
    }
    atomic_store(&sd_operation,SD_IDLE);
}
static bool sd_call(unsigned op,int page){
    sd_page=page;sd_ok=false;sd_result="SD timeout";
    atomic_store(&sd_operation,op);
#if defined(STUDIO_HOST) && !defined(STUDIO_THREADS)
    sd_service();
#else
    while(atomic_load(&sd_operation)!=SD_IDLE)tight_loop_contents();
#endif
    return sd_ok;
}
static void page(int n){
    if(n<0)return;
    if(!sd_call(SD_LIST,n)){s->files.count=0;message("SD directory error");}
    else if(!s->files.count&&n)page(n-1);
    else message("Return open  /  TAB back  /  + * page");
}
static void text(int,int,int,const char *,...);
static const char *state(void);
#include "sc55.inc"
#include "track_ui.inc"
static void action(int k){
    if(!k)return;
    if(k==127)k=FILES; // Atari K: Tab and SDK Tab
    int previous=s->confirm;s->confirm=0;s->dirty=true;
    if(s->sc){sc_action(k);return;}
    if(live()&&k=='Z'){sc_start();return;}
    if(axfb()){fb_action(k,previous);return;}
    Library *l=&s->files;Song *a=song();
    if(k==STOP||(k==PLAY&&(s->playing||s->record))){message("Stopped");stop();return;}
    if(k==28)k='-';
    if(k==29)k='=';
    if(k==30)k='+';
    if(k==31)k='*';
    if(tracking()&&!s->browser&&k!=FILES&&k!=LOOP){
        mt_key(k,previous);return;
    }
    if(tracking()&&k==LOOP&&(s->playing||s->record)){message("Stop before changing loop");return;}
    if(k==LOOP){s->loop=!s->loop;return;}
    if(k==MUTE&&!s->record){
        s->mute^=1<<s->ch;emit(176+s->ch,64,0);emit(176+s->ch,123,0);return;
    }
    if(live()&&k>='1'&&k<='8'){s->slider=k-'1';return;}
    if(live()&&(k=='<'||k=='>'||k=='V'||k=='F')){
        int j=s->slider,v=clamp(s->controls[j]+(k=='<'||k=='F'?-4:4),0,127);
        emit(176+s->ch,control_id[j],v);
        if(s->record&&insert_event(a,(Event){s->play,176+s->ch,control_id[j],v,edit_track(a,s->ch)})<0){
            stop();message("Event limit");
        }
        return;
    }
    if(s->playing||s->record){message("X stops transport before editing");return;}
    if(k==FILES){uiModal(&s->g);stop();s->browser=!s->browser;if(s->browser)page(0);else message("Ready");return;}
    if(s->browser){
        if(k=='-')l->index=clamp(l->index-1,0,15);
        if(k=='='&&l->index+1<l->count)l->index++;
        if(k=='+')page(l->page-1);
        if(k=='*')page(l->page+1);
        if(k!=155||!l->count)return;
        if(s->changed&&previous!=155){s->confirm=155;message("Return again discards edits");return;}
        s->undo=false;
        if(!sd_call(SD_OPEN,0)){message("Read error, invalid or too large");return;}
        if(tracking()){
            if(be16(other()->raw+10)>16){
                // Accept one extra conductor track only if it has no channel data.
                Song *b=other();bool conductor=be16(b->raw+10)==17;
                for(int i=0;i<b->n;i++)if(!b->e[i].tr&&b->e[i].st<240)conductor=false;
                if(!conductor){message("More than 16 tracks");return;}
                for(int i=0;i<b->n;i++)if(b->e[i].tr)b->e[i].tr--;
            }
            uiModal(&s->g);s->bank^=1;strcpy(s->name,l->names[l->index]);
            mt_reset(true);mt_seek(0);message("Loaded");return;
        }
        // Limit playback in emit(), never discard hidden events on import.
        uiModal(&s->g);s->bank^=1;strcpy(s->name,l->names[l->index]);setup_view();
        message(beat()?"RD-6 grid / other events retained":"Loaded");return;
    }
    if(live()&&(k=='E'||k==155||k=='D'||k=='Q'||k=='A'))return;
    if(beat()){
        if(k>='1'&&k<='8'){s->sel=k-'1';s->pitch=drums[s->sel];return;}
        if(k==PROGRAM||k=='O'||k=='F'||k=='V'||k==CHANNEL||k=='B')return;
    }
    int i=find_note();
    switch(k){
    case NEW_SONG:
        if(s->changed&&previous!=k){s->confirm=k;message("N again discards edits");break;}
        a->n=a->end=0;a->raw[9]=0;a->ppq=480;setup_view();strcpy(s->name,"UNTITLED");message("New");break;
    case SAVE_COPY:{
        s->undo=false;sd_call(SD_COPY,0);const char *result=sd_result;
        if(!strcmp(result,"Saved and verified"))s->changed=false;
        message(result);break;}
    case UNDO:if(s->undo){s->bank^=1;s->changed=true;message("Undo / redo");}break;
    case PLAY:if(a->n)start(false);break;
    case RECORD:
        for(int j=0;j<a->n;j++){
            Event e=a->e[j];
            if(e.st==255&&a->raw[256*e.a+e.b]==81){message("Record into a new 120 BPM song");return;}
        }
        start(true);break;
    case CHANNEL:case 'B':
        if(!beat()){stop();s->ch=(s->ch+(k=='B'?15:1))%16;}break;
    case PROGRAM:case 'O':{
        int v=(s->program[s->ch]+(k=='O'?127:1))%128;
        if(a->n==MAX_EVENTS){message("Event limit");break;}
        checkpoint();s->program[s->ch]=v;emit(192+s->ch,v,0);
        int pos=insert_event(a,(Event){s->step*s->unit,192+s->ch,v,0,edit_track(a,s->ch)});
        // A patch selected after creating a note must still sound on its attack.
        Event pc=a->e[pos];
        while(pos&&a->e[pos-1].t==pc.t&&note(a->e[pos-1])){
            a->e[pos]=a->e[pos-1];pos--;
        }
        a->e[pos]=pc;break;}
    case 'V':case 'F':s->cc=clamp(s->cc+(k=='V'?4:-4),0,127);emit(176+s->ch,74,s->cc);break;
    case '-':case '=':
        if(beat())s->pitch=drums[s->sel=clamp(s->sel+(k=='-'?-1:1),0,RD_COUNT-1)];
        else{s->pitch=clamp(s->pitch+(k=='-'?1:-1),0,127);s->base=clamp(s->base,s->pitch-15,s->pitch);}
        break;
    case '+':case '*':s->step=clamp(s->step+(k=='+'?-1:1),0,0xfffffff/s->unit-33);break;
    case 'J':case 'K':s->step=clamp(s->step+(k=='J'?-16:16),0,0xfffffff/s->unit-33);break;
    case 155:case TOGGLE:grid_edit(false);break;
    case 'D':grid_edit(true);break;
    case '<':case '>':
        s->vel=clamp((i<0?s->vel:a->e[i].b)+(k=='<'?-4:4),1,127);
        if(i>=0){checkpoint();a->e[i].b=s->vel;}break;
    case 'Q':case 'A':{
        int j=i<0?-1:partner(a,i);
        int len=j<0?s->duration:(int)((a->e[j].t-a->e[i].t)/s->unit);
        s->duration=clamp(len+(k=='Q'?1:-1),1,32);
        if(j>=0){checkpoint();Event e=a->e[j];e.t=a->e[i].t+s->duration*s->unit;remove_event(a,j);insert_event(a,e);}
        break;}
    }
    s->cursor=s->step/16*16;
}
static void text(int x,int y,int c,const char *fmt,...){
    if(s->g.strip&&(uiScale(&s->g,y+16)<=s->g.top||uiScale(&s->g,y)>=s->g.top+30))return;
    char line[81];va_list args;va_start(args,fmt);vsnprintf(line,sizeof line,fmt,args);va_end(args);
    label(&s->g,x,y,c,line);
}
static const char *state(void){return s->record?"REC":s->playing?"PLAY":"STOP";}
#include "fbview.inc"
#include "scview.inc"
static void draw(void){
    if(tracking()){mt_draw();return;}
    Gui *g=&s->g;Song *a=song();g->count=0;
    box(g,0,0,640,480,0);box(g,0,0,640,24,4);
    if(s->sc){sc_draw(g);return;}
    if(axfb()){fb_draw(g);return;}
    text(8,4,7,"picoMIDI   /   %s    %s%s",title(),s->name,s->changed?" *":"");
    text(464,4,7,"%s   %4d / 1536",state(),a->n);
    const char *names[]={"New","Files","Save as","Undo","Play","Stop","Record","Loop"};
    const char keys[]="N\tWU XRL";
    if(!s->browser){
        for(int i=0;i<7;i++)uiButton(g,(Hit){8+i*79,30,74,24,keys[i]},names[i],i==6?3:6);
        uiSwitch(g,(Hit){561,30,74,24,'L'},"Loop",s->loop);
    }
    if(s->browser){
        uiFiles(g,&s->files);
    }else{
        if(live()){
            text(12,72,6,"DIN IN   >   Controller bank    /    Last note %03d",s->lastnote);
            for(int i=0;i<8;i++){
                int y=106+38*i;
                text(12,y,i==s->slider?3:7,"%d %-11s %02d",i+1,controls[i],control_id[i]);
                uiSlider(g,(Hit){150,y,280,16,SLIDER+i},s->controls[i],127,i==s->slider?3:6);
                text(440,y,7,"%03d",s->controls[i]);
            }
            text(12,412,3,"1-8 select     < > adjust     O P change program");
        }else{
        uiPaintBox(g,(Hit){64,84,416,288,GRID});
        uiPaintBox(g,(Hit){64,378,416,53,VELOCITY});
        int first=s->cursor;
        if(s->playing||s->record)first=s->play/s->unit/16*16;
        int col=(s->playing||s->record)?(int)(s->play/s->unit)-first:s->step-first;
        for(int c=0;c<16;c++)text(68+c*26,64,c%4?7:3,"%02d",c+1);
        int height=beat()?36:18;
        for(int r=0;r<(beat()?RD_COUNT:16);r++){
            int p=row_pitch(r),y=84+height*r;
            if(uiScale(g,y+height)<=g->top||uiScale(g,y)>=g->top+30)continue;
            static const char *notes[]={"C","C#","D","D#","E","F","F#","G","G#","A","A#","B"};
            if(beat()){
                static const char *shortname[]={"Bass","Clap","Snare","Hat C","Tom L","Hat O","Tom H","Cymbal"};
                text(6,y+10,p==s->pitch?3:7,"%s",shortname[r]);
            }
            else text(8,y,p==s->pitch?3:7,"%s%d",notes[p%12],p/12-1);
            for(int c=0;c<16;c++)box(g,64+c*26,y,25,height-2,c==col?6:4);
            if(p==s->pitch)box(g,64+col*26,y,25,height-2,7);

        }
        if(g->top<uiScale(g,431)&&g->top+30>uiScale(g,84))for(int i=0;i<a->n;i++){
            Event e=a->e[i];if(!note(e)||(e.st&15)!=s->ch)continue;
            int c=(int)(e.t/s->unit)-first;
            if(c>=16)break;
            int r=15+s->base-e.a;
            if(beat())r=lane(e.a);
            if(r<0||r>=16)continue;
            if(c>=0)box(g,66+c*26,430-e.b*52/127,18,e.b*52/127+1,3);
            if(uiScale(g,84+(r+1)*height)<=g->top||uiScale(g,87+r*height)>=g->top+30)continue;
            int j=partner(a,i);
            int len=j<0?1:(int)((a->e[j].t-e.t+s->unit-1)/s->unit);
            if(c+len<=0)continue;
            int left=clamp(c,0,15),right=clamp(c+len,left+1,16);
            box(g,65+left*26,87+r*height,(right-left)*26-3,height-7,e.a==s->pitch?3:2);
        }
        text(6,388,3,"VEL");text(6,410,7,"%06d",first+1);
        }
        text(494,66,6,"CHANNEL %02d %s",s->ch+1,s->mute&(1<<s->ch)?"MUTE":"");
        if(beat())text(494,88,3,"%s",voices[s->sel]);
        else text(494,88,7,"Program    %03d",s->program[s->ch]+1);
        if(!live()){
        text(494,109,7,"Note       %03d",s->pitch);
        int i=find_note(),j=i<0?-1:partner(a,i);
        text(494,130,7,"Velocity   %03d",i<0?s->vel:a->e[i].b);
        text(494,151,7,"Ticks   %6lu",(unsigned long)(j<0?(unsigned)(s->duration*s->unit):a->e[j].t-a->e[i].t));
        if(beat())text(494,172,6,"RD-6   DIN OUT 1");
        else text(494,172,7,"CC 74      %03d",s->cc);
        text(494,193,6,"PPQN     %5d",a->ppq);
        }else{
            uiButton(g,(Hit){494,109,137,28,'Z'},"Z Axiom SC-55",3);
            text(494,148,7,"1 - 8 select");
            text(494,170,7,"F V adjust");
        }
        const char *items[]={"Ch -","Ch +","PC -","PC +","Vel -","Vel +","Len -","Len +","CC -","CC +","Prev","Next","Mute","Erase"};
        if(live()){
            uiButton(g,(Hit){494,284,66,24,'F'},"CC -",4);
            uiButton(g,(Hit){565,284,66,24,'V'},"CC +",4);
            uiButton(g,(Hit){494,316,137,24,'M'},"Mute",4);
        }
        if(beat()){
            const char *buttons[]={"Voice -","Voice +","Step -","Step +","Vel -","Vel +","Len -","Len +","Prev","Next","Mute","Erase"};
            for(int k=0;k<12;k++)uiButton(g,(Hit){494+k%2*71,221+k/2*34,66,29,"-=+*<>AQJKMD"[k]},buttons[k],4);
        }else for(int k=0;k<(live()?4:14);k++)uiButton(g,(Hit){494+k%2*71,221+k/2*29,66,24,"BCOP<>AQFVJKMD"[k]},items[k],4);
    }
    text(8,438,6,"%s",s->msg);
    if(s->browser)text(8,460,7,"Select a file then Open   /   RETURN open   TAB cancel");
    else if(live())text(8,460,7,"TAB files   SPACE play   R rec   X stop   W save   H res  ESC exit");
    else text(8,460,7,"TAB files   RETURN toggle   SPACE play   R rec   W save   H res  ESC exit");
}
// Controls dispatch logical actions. The MIDI model knows nothing of HID.
static void control(uiAction a){
    int k=a.key;
    bool wheel=a.raw.id==UIEVT_MOUSEWHEEL;
    if(s->sc){
        if(k>=SLIDER&&k<SLIDER+8){
            int i=k-SLIDER;
            if(!s->fb.learn)sc_set(i,s->controls[i]+a.value);
        }else if(!wheel)sc_action(k);
        return;
    }
    if(tracking()&&k==MT_STEPS){
        if(s->playing||s->record)return;
        if(wheel)action(a.value>0?'+':'*');
        else if(a.raw.id==UIEVT_MOUSEBUTTONDOWN&&a.x>=0&&a.x<624){
            int cell=a.x/39;
            uint32_t pos=s->pageStart+cell*mt_step();
            if(pos>MT_END)return;
            s->cursor=pos;s->confirm=0;
            if(s->accents[cell]){
                s->pitch=s->steps[cell];s->vel=s->accents[cell];
                if(a.raw.params.mouse.changedButton==3)action('D');
            }else if(a.raw.params.mouse.changedButton==1)action('E');
        }
    }else if(tracking()&&k==MT_LIST){
        if(wheel)action(a.value>0?'-':'=');
        else if(!s->record&&!s->playing&&a.y>=0&&a.y<336&&a.x>=0&&a.x<279){
            if(s->sel!=a.y/21&&s->monitoring)mt_silence();
            s->sel=a.y/21;s->confirm=0;
            if(a.raw.id==UIEVT_MOUSEBUTTONDOWN&&a.x>=62&&a.x<105)action('M');
        }
    }else if(k==FILES_LIST){
        s->confirm=0;
        if(wheel)action(a.value>0?'-':'=');
        else s->files.index=a.value;
    }else if(k>=SLIDER&&k<SLIDER+8){
        if(axfb()){
            if(s->fb.learn)return;
            int i=k-SLIDER;
            fb_set(i,wheel?clamp(fb_raw(i)+a.value,0,127):a.value);
            return;
        }
        int j=s->slider=k-SLIDER,id=control_id[j];
        int v=wheel?clamp(s->controls[j]+4*a.value,0,127):a.value;
        emit(176+s->ch,id,v);
        if(s->record&&insert_event(song(),(Event){s->play,176+s->ch,id,v,edit_track(song(),s->ch)})<0){
            stop();message("Event limit");
        }
    }else if(k==GRID||k==VELOCITY){
        if(s->playing||s->record)return;
        if(wheel){action(a.value>0?'-':'=');return;}
        s->step=s->cursor+clamp(a.x/26,0,15);
        if(k==VELOCITY){
            int i=find_note();s->vel=clamp((53-a.y)*127/53,1,127);
            if(i>=0){if(a.raw.id==UIEVT_MOUSEBUTTONDOWN)checkpoint();song()->e[i].b=s->vel;}
        }else{
            s->sel=beat()?clamp(a.y/36,0,RD_COUNT-1):clamp(a.y/18,0,15);s->pitch=row_pitch(s->sel);
            if(a.raw.params.mouse.changedButton==3)action('D');
            else if(a.raw.params.mouse.changedButton==1&&(beat()||find_note()<0))action('E');
        }
    }else if(!wheel)action(k);
    s->dirty=true;
}
static void pump(void){
    uiEvent e;uiAction a;Gui *g=&s->g;
    bool demo=s->service==PD_GUI;
    while(getNextEvent(&g->mouse,&e)){
        if(demo)s->status_dirty=true;
        if(uiDispatch(g,e,&a)){
            if(s->service==PD_DESK){
                deskKey(&s->desk,e.id==UIEVT_MOUSEWHEEL?(a.value>0?'-':'='):a.key);
                s->dirty=true;uiModal(g);
            }else if(demo){demoAction(g,&s->demo,a);s->dirty=true;}
            else control(a);
            // Don't target newly opened dialogs with old queued clicks.
            if(!g->count){g->mouse.tail=g->mouse.head;break;}
        }
    }
}
// A frame is scheduled by the Pico clock, independently of Atari polls.
// Pointer-only motion uses the saved cursor footprint. A demo status-only
// update touches the second strip. Skip idle and unchanged playback steps.
static void present(bool force){
    Gui *g=&s->g;uint64_t now=time_us_64();
    if(!force&&now<s->next_frame)return;
    s->next_frame=now+16667;
    bool mouse=g->mouse.head!=g->mouse.tail;
    if(mouse)pump();
    unsigned step=s->service>=PD_GUI&&!tracking()?0:s->play/s->unit;
    if((s->playing||s->record)&&step!=s->last_step)s->dirty=true;
    s->last_step=step;
    if(!mouse&&!s->dirty&&!s->status_dirty)return;
    uiPointer(g,false);
    bool full=s->dirty;
    s->dirty=false;
    if(full||s->status_dirty){
        s->status_dirty=false;
        if(tracking())mt_overview();
        for(int y=full?0:30;y<(full?uiScale(g,480):uiScale(g,50));y+=30){
            g->strip=studio_strip();g->top=y;
            if(!full){
                memcpy(g->strip,g->fb+80*y,2400*sizeof(uint32_t));
                demoStatus(g);
            }else if(s->service==PD_DESK)deskPaint(g,&s->desk);
            else if(s->service==PD_GUI)demoPaint(g,&s->demo);
            else draw();
            uiPresentStrip(g);
            studio_tick();
        }
    }
    uiPointer(g,true);
}

static void close_session(void){
    if(s->service<PD_GUI||tracking()||axfb())stop();
    while(s->pending||s->head!=s->tail){
        midiDrain(s->fifo,s->head,&s->tail);
        if(s->pending&&s->head==s->tail){s->pending=0;stop();}
    }
    midiWait();uiStopUSB();s=NULL;
}
static bool handle(unsigned id,unsigned key,uint8_t *p,Studio *initial){
    unsigned service=id&0xf7;
    if(service!=PD_FB&&service!=PD_TRACK&&(service<PD_EDITOR||service>PD_DESK))return false;
    if(!s){
        if(key!='?'||!initial)return false;
        s=initial;memset(s,0,sizeof *s);
        uiInit(&s->g,studio_frame(),studio_face);s->service=service;
        s->vel=96;s->duration=1;s->cc=64;s->loop=beat();
        for(int i=0;i<8;i++)s->controls[i]=64;
        if(service==PD_DESK)s->dirty=true;
        else if(service==PD_GUI){demoInit(&s->demo);s->dirty=true;}else if(!axfb())action('N');
        if(axfb()){
            fb_init();
            s->fb.loaded=sd_call(SD_FB_READ,0);
            fb_kit();
            message(s->fb.loaded?"SD mapping / kit sent":"Default map / kit sent / T learn");
        }
        if(!uiStartUSB(&s->g.mouse))message("USB unavailable");
    }
    if(service!=(unsigned)s->service)return false;
    studio_tick();

    if((axfb()||s->sc)&&s->fb.save){
        s->fb.save=false;
        s->fb.loaded=sd_call(SD_FB_SAVE,0);
        message(s->fb.loaded?"Mapping saved and verified":"SD error / map in RAM only");
    }
    if(key==27&&s->changed&&(s->confirm!=27||s->lastcmd==(int)(id*256+key))){
        if(s->record||s->playing)stop();
        s->confirm=27;s->lastcmd=id*256+key;
        message("Unsaved! ESC again exits / W saves");
        s->browser=false;s->row=20;
    }else if(key==27){pd_init(p,service,0,PD_EXIT);close_session();return true;}
    if(s->lastcmd!=(int)(id*256+key)){
        s->lastcmd=id*256+key;
        if(key=='H'&&!s->sc&&!s->playing&&!s->record){
            bool target=!s->g.wide;
            uint32_t *fb=studio_switch(target);
            if(!fb){target=false;fb=studio_switch(false);}
            if(!fb){close_session();return false;}
            s->g.wide=target;s->g.fb=fb;s->g.drawn=false;
            s->g.capture=0;s->confirm=0;
            message(target?"800 x 600   H returns to VGA":"640 x 480   H selects SVGA");
        }else if(service==PD_DESK){if(key){deskKey(&s->desk,key);s->dirty=true;}}
        else if(key&&service==PD_GUI){demoAction(&s->g,&s->demo,(uiAction){.key=key});s->dirty=true;}
        else if(key)action(key);

    }
    studio_tick();
#if defined(STUDIO_HOST) && !defined(STUDIO_THREADS)
    present(true);
#else
    present(key!=0);
#endif
    if(service==PD_DESK){
        int row=s->row;char line[41]={0};
        const uiEntry *entry=&apps[s->desk.index];
        if(s->desk.launch){
            pd_init(p,service,0,PD_EXIT);
            p[6]=s->desk.launch;p[7]=p[6]^255;
            close_session();return true;
        }
        if(row==0)strcpy(line," picoMIDI / Applications");
        if(row==2)snprintf(line,sizeof line," Group   %s",groups[entry->group]);
        if(row==4)snprintf(line,sizeof line," D2:>%s>%s.COM",entry->dir,entry->name);
        if(row==5)snprintf(line,sizeof line," %.38s",entry->help);
        if(row==8)strcpy(line," 1-5 group   - = select    ESC DOS");
        if(row==9)strcpy(line,s->desk.confirm?" RETURN again to confirm":" RETURN open   H resolution");
        pd_init(p,service,row,0);pd_text(p,line,row==0||row==4);
        s->row=(row+1)%10;return true;
    }
    if(service==PD_GUI){
        static const char *lines[]={" picoMIDI / VGA GUI LAB"," USB mouse on Pico"," Keyboard via Atari SIO"," Drag the window title"," < > adjust slider"," SPACE toggle output"," T theme    I about"," RETURN closes About"," ESC return to DOS"};
        pd_init(p,service,s->row,0);pd_text(p,s->row<9?lines[s->row]:"",!s->row);
        s->row=(s->row+1)%24;return true;
    }

    int r=s->row++;s->row%=24;
    char t[48]={0};
    if(s->sc){sc_panel(p,r);return true;}
    if(axfb()){fb_panel(p,r);return true;}
    if(beat()){
        if(!r)snprintf(t,sizeof t," MIDIBEAT / RD-6    CH 10    %s",state());
        if(r==1)snprintf(t,sizeof t," SD %.12s %s",s->name,s->changed?"*":"");
        if(r==2)strcpy(t,s->mute?" DIN OUT 1   MUTED":" DIN OUT 1   RD-6 + GM");
        if(r==3)strcpy(t," KEY  INSTRUMENT     NOTE");
        if(r>=4&&r<12){
            int i=r-4;
            snprintf(t,sizeof t,"%c %d   %-13s  %02d",i==s->sel?'>':' ',i+1,voices[i],drums[i]);
        }
        if(r==20)snprintf(t,sizeof t," %.38s",s->msg);
        if(r==21)strcpy(t," 1-8 voice   + * step   RETURN hit");
        if(r==22)strcpy(t," < > velocity    M mute   H display");
        if(r==23)strcpy(t," X stop  W save  TAB files  ESC quit");
        pd_init(p,service,r,PD_ACTIVITY);pd_text(p,t,!r||r==3||r==s->sel+4);
        for(int i=0;i<RD_COUNT;i++){p[48+i]=s->bars[i];if(s->bars[i])s->bars[i]--;}
        return true;
    }
    if(tracking()){
        mt_panel(r,t);
        pd_init(p,service,r,PD_ACTIVITY);pd_text(p,t,!r||r==3||r==s->sel+4);
        for(int i=0;i<16;i++){p[48+i]=s->bars[i];if(s->bars[i])s->bars[i]--;}
        return true;
    }
    if(!r)snprintf(t,sizeof t," picoMIDI  /  %s      %s",title(),state());
    if(r==1)snprintf(t,sizeof t," SD %.12s %s",s->name,s->changed?"*":"");
    if(r==2)snprintf(t,sizeof t," MIDI DIN   /   CH %02d   PC %03d",s->ch+1,s->program[s->ch]+1);
    if(r==3)strcpy(t," CH   PROGRAM    MIX           VELOCITY");
    if(r>=4&&r<20){
        int i=r-4;snprintf(t,sizeof t,"%c%02d     %03d      %s",s->ch==i?'>':' ',i+1,s->program[i]+1,s->mute&(1<<i)?"MUTE":"ON");
    }
    if(r==20)snprintf(t,sizeof t," %.38s",s->msg);
    if(r==21)strcpy(t,live()?" Z Axiom SC-55  1-8 control  < > change":" - = pitch   + * time   J K page");
    if(r==22)strcpy(t," B C channel  O P patch  M mute");
    if(r==23)strcpy(t," X stop  W save  TAB files  ESC quit");
    pd_init(p,service,r,PD_ACTIVITY);pd_text(p,t,!r||r==3||r==s->ch+4);
    for(int i=0;i<16;i++){p[48+i]=s->bars[i];if(s->bars[i])s->bars[i]--;}
    return true;
}

// Single request / reply mailbox. Only core 0 publishes requests, and only
// core 1 reads or mutates Studio outside the explicit SD ownership transfer.
// A packet never points at the SIO stack. Exit acknowledges before reuse.
enum { FREE, REQUEST, REPLY, RUN, CANCEL };
static struct {
    atomic_uint state;
    unsigned id,key;
    uint8_t packet[PD_SIZE];
    Studio *initial;
    bool ok,closed;
    uint64_t deadline;
} link_pd;
bool studio_active(void){return atomic_load(&link_pd.state)!=FREE;}
bool studio_worker(void){
    unsigned op=atomic_load(&link_pd.state);
    if(op==FREE)return false;
    if(op==REQUEST){
        link_pd.ok=handle(link_pd.id,link_pd.key,link_pd.packet,link_pd.initial);
        link_pd.closed=s==NULL;
        atomic_store(&link_pd.state,REPLY);
    }else if(op==RUN){
        studio_tick();
        present(false);
    }else if(op==CANCEL){
        if(s)close_session();
        atomic_store(&link_pd.state,REPLY);
    }
    return true;
}
void studio_poll(void){
    if(time_us_64()<link_pd.deadline)return;
    atomic_store(&link_pd.state,CANCEL);
    while(atomic_load(&link_pd.state)!=REPLY){
        // An abandoned mouse action must never perform a delayed file write.
        atomic_store(&sd_operation,SD_IDLE);
#if defined(STUDIO_HOST) && !defined(STUDIO_THREADS)
        studio_worker();
#endif
    }
    din_release();atomic_store(&link_pd.state,FREE);
}
bool studio_request(unsigned id,unsigned key,uint8_t *p){
    link_pd.initial=NULL;
    if(!studio_active()){
        if(key!='?'||!gm_begin())return false;
        link_pd.initial=studio_claim();
    }
    link_pd.id=id;link_pd.key=key;
    atomic_store(&link_pd.state,REQUEST);
    while(atomic_load(&link_pd.state)!=REPLY){
#if defined(STUDIO_HOST) && !defined(STUDIO_THREADS)
        studio_worker();
#else
        sd_service();
#endif
    }
    if(link_pd.ok)memcpy(p,link_pd.packet,PD_SIZE);
    link_pd.deadline=time_us_64()+5000000;
    if(link_pd.closed)din_release();
    atomic_store(&link_pd.state,link_pd.closed?FREE:RUN);
    return link_pd.ok;
}
