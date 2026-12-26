/* Platform independent. Include once after supplying din_byte and now_ms. */
#include <stdint.h>
#include <string.h>
#include <stdio.h>
typedef uint8_t U;
typedef struct { U n,b[32]; } Packet;
typedef struct { const char *name; Packet frames[2]; } Action;
typedef struct {
    const char *name,*role,*voices,*controls,*sysex;
    unsigned mask,channel,priority;
    U len,key[7];
    Packet probe,reply;
    U notes[128],programs[128];
    unsigned count;
    Action actions[4];
} Profile;
#include "catalog.h"
#include "sd_profiles.h"
#include <stdatomic.h>
static U enabled[LIMIT], found[LIMIT], thru, live;
static _Atomic U program[16], dirty=1;
static int selected, action, page, playing, scanning, probe, answered;
static uint32_t deadline;
static char title[25];

static char notice[41]="S SCAN OR M MANUAL", unknown[41];
static void send(const U *b,int n){ while(n--) din_byte(*b++); }
static int route(int ch){
    int best=-1;
    for(int i=0;i<N;i++)
        if(enabled[i] && (profile_at(i)->mask & (1u<<ch)) &&
           (best<0 || profile_at(i)->priority>profile_at(best)->priority)) best=i;
    return best;
}
static void channel(U s,U a,U b){
    int ch=s&15, i=route(ch);
    if(i<0) return;
    const Profile *p=profile_at(i);
    U type=s&240;
    if(type==192){
        if(!strcmp(p->role,"drums")) return;
        a=p->programs[a];
        if(a==255) return;
        program[ch]=a;
        dirty=1;
    } else if(type<=160){
        a=p->notes[a];
        if(a==255) return;
    }
    din_byte(type|(p->channel?p->channel-1:(unsigned)ch));
    din_byte(a);
    if(type!=192 && type!=208) din_byte(b);
}
static void stop(void){
    if(live) for(int i=0;i<16;i++){
        channel(176+i,64,0);
        channel(176+i,123,0);
    }
    playing=live=scanning=0;
    dirty=1;
}
static void detect(int i,U id){
    enabled[i]=found[i]=answered=dirty=1;
    snprintf(notice,41,"ID %02X %s",id,profile_at(i)->name);
}
static void identify(U *b,int n){
    if(!scanning || n<6) return;
    if(b[1]==126 && b[3]==6 && b[4]==2 && n==(b[5]?15:17)){
        int len=n-10;
        for(int i=0;i<N;i++)
            if(profile_at(i)->len==len && !memcmp(b+5,profile_at(i)->key,len)){
                detect(i,b[2]); return;
            }
        int slot=load_local(b+5,len,b[2]);
        if(slot>=0){detect(slot,b[2]);return;}
        answered=dirty=1;
        int pos=snprintf(unknown,41,"ID %02X KEY",b[2]);
        for(int j=0;j<len;j++) pos+=snprintf(unknown+pos,41-pos," %02X",b[5+j]);
        return;
    }
    for(int i=0;i<N;i++){
        const Packet *r=&profile_at(i)->reply;
        if(!r->n || n<r->n+4 || memcmp(b,r->b,r->n)) continue;
        /* Yamaha single-packet ID dump, 14-bit length and 7-bit checksum. */
        int k=r->n, size=b[k]*128+b[k+1], sum=0;
        if(!size || size+4+k!=n) continue;
        for(int j=k+2;j<n-1;j++) sum+=b[j];
        if(!(sum&127)) detect(i,b[3]);
    }
}
static U buf[512],status,first;
static int used,half;
static void receive(U b){
    if(b>=248) return;
    if(b&128){
        if(b==247 && used && used<512){
            buf[used++]=b;
            identify(buf,used);
        }
        used=half=status=0;
        if(b==240) buf[used++]=b;
        if(b<240) status=b;
    } else if(used){
        if(used<512) buf[used++]=b;
    } else if(status && live){
        if((status&224)==192) channel(status,b,0);
        else if(half){ channel(status,first,b); half=0; }
        else { first=b; half=1; }
    }
}
static void tick(void){
    uint32_t now=now_ms();
    if(scanning && (int32_t)(now-deadline)>=0){
        while(probe<N && !profile_at(probe)->probe.n) probe++;
        if(probe<N){
            const Packet *p=&profile_at(probe++)->probe;
            send(p->b,p->n); deadline=now+800;
        } else {
            scanning=0; dirty=1;
            if(!answered) strcpy(notice,"NO REPLY - M MANUAL / CHECK MIDI OUT");
        }
    }
}
static void key(int c){
    const Profile *p=profile_at(selected);
    dirty=1;
    switch(c){
    case 'X': stop(); break;
    case 'S': {
        static const U request[]={240,126,127,6,1,247};
        stop();
        for(int i=0;i<N;i++) if(found[i]) enabled[i]=found[i]=0;
        memset(enabled+BUILT,0,EXTRA);
        memset(found+BUILT,0,EXTRA);
        extras=0;
        if(selected>=BUILT)selected=action=0;
        used=half=status=probe=answered=0;
        unknown[0]=0;
        strcpy(notice,"SCANNING MIDI RETURN...");
        scanning=1; send(request,6); deadline=now_ms()+800;
        break;
    }
    case 'N': selected=(selected+1)%N; action=0; break;
    case 'M': stop(); enabled[selected]^=1; found[selected]=0;
        strcpy(notice,"MANUAL PROFILE SELECTION"); break;
    case 'A': if(p->count) action=(action+1)%p->count; break;
    case 'Y':
        if(!enabled[selected] || !p->count){strcpy(notice,"ENABLE A PROFILE WITH SYSEX FIRST");break;}
        stop();
        for(int i=0;i<2;i++){
            const Packet *f=p->actions[action].frames+i;
            send(f->b,f->n);
        }
        strcpy(notice,"SYSEX SENT - CHECK DEVICE"); break;
    case 'L': stop(); status=half=0; live=1; break;
    case 'T': thru^=1; break;
    case 'V': page=(page+1)%3; break;
    case 'K': unknown[0]=0; break;
    }
}
static char screen[30][41];
#define ROW(i,...) snprintf(screen[i],41,__VA_ARGS__)
static void draw(void){
    const Profile *p=profile_at(selected);
    dirty=0;
    memset(screen,0,sizeof screen);
    ROW(0," PICOMIDI   %s   OUT2 THRU %s",scanning?"SCAN":live?"LIVE":playing?"PLAY":"STOP",thru?"ON":"OFF");
    ROW(1,"%s",notice);
    ROW(2,"%s",unknown[0]?unknown:"S SCAN  N PROFILE  M TOGGLE  V VIEW");
    ROW(3,"%s",unknown[0]?"UNKNOWN: ADD SYSEX/VOICES/ROLE. K OK":"L LIVE  X STOP  T THRU  B NEXT  P PLAY");
    ROW(4,"%s %s",p->name,enabled[selected]?(found[selected]?"AUTO":"MANUAL"):"OFF");
    ROW(5,"A ACTION: %s",p->count?p->actions[action].name:"NONE");
    ROW(6,"Y SEND   %s",title[0]?title:"NO SONG");
    if(!page){
        ROW(7,"SRC  MODULE                 CH  PATCH");
        for(int j=0;j<16;j++){
            int i=route(j);
            if(i<0) ROW(j+8,"%02d   -",j+1);
            else ROW(j+8,"%02d   %-20s   %02u  %03u",j+1,profile_at(i)->name,
                     profile_at(i)->channel?profile_at(i)->channel:(unsigned)j+1,program[j]);
        }
    } else if(page==1){
        const char *details[]={p->role,p->voices,p->controls,p->sysex};
        for(int i=0;i<4;i++)
            for(int j=0;j<4 && j*39<(int)strlen(details[i]);j++)
                ROW(8+i*4+j,"%.39s",details[i]+39*j);
    } else for(int i=0;i<N && i<16;i++)
        ROW(8+i,"%c %-20s %s",selected==i?'>':' ',profile_at(i)->name,
            enabled[i]?(found[i]?"AUTO":"MANUAL"):"OFF");
}
