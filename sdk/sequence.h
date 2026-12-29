// Portable short-sequence library. Keep absolute ticks so editing never
// changes the following delta times. Preserve opaque metadata in raw[].
#pragma once
#include <stdint.h>
#include <string.h>
#include <stdbool.h>
enum { MAX_EVENTS=1536, MAX_FILE=16384 };
typedef struct { uint32_t t; uint8_t st,a,b,tr; } Event;
typedef struct { Event e[MAX_EVENTS]; uint8_t raw[MAX_FILE]; int n,ppq; uint32_t end; } Song;
static inline int length_of(int st){return (st&224)==192?1:2;}
static inline bool note(Event e){return (e.st>>4)==9&&e.b;}
static inline bool off(Event e){return (e.st>>4)==8||((e.st>>4)==9&&!e.b);}
static inline int partner(Song *s,int i){
    Event a=s->e[i];int depth=0;
    for(int j=i+1;j<s->n;j++){
        Event b=s->e[j];
        if(b.tr!=a.tr||b.a!=a.a||((b.st^a.st)&15))continue;
        if(note(b))depth++;
        if(off(b)&&depth--==0)return j;
    }
    return -1;
}
static inline int insert_event(Song *s,Event e){
    if(s->n>=MAX_EVENTS)return -1;
    int i=s->n++;
    while(i&&s->e[i-1].t>e.t){s->e[i]=s->e[i-1];i--;}
    s->e[i]=e;return i;
}
static inline void remove_event(Song *s,int i){
    s->n--;memmove(s->e+i,s->e+i+1,(s->n-i)*sizeof(Event));
}
static inline int vlq(uint8_t **p,uint8_t *end){
    int v=0;
    for(int i=0;i<4&&*p<end;i++){
        unsigned b=*(*p)++;v=(v<<7)|(b&127);
        if(b<128)return v;
    }
    return -1;
}
static inline unsigned be16(uint8_t *p){return p[0]*256u+p[1];}
static inline bool decode(Song *s,int size){
    uint8_t *p=s->raw;
    if(size<14||size>MAX_FILE||memcmp(p,"MThd\0\0\0\6",8))return false;
    uint8_t *end=p+size;
    unsigned format=be16(p+8),tracks=be16(p+10);
    s->ppq=be16(p+12);s->n=0;s->end=0;
    if(format>1||!tracks||tracks>64||(!format&&tracks!=1)||s->ppq<4||s->ppq>32767)return false;
    p+=14;
    for(unsigned tr=0;tr<tracks;tr++){
        if(end-p<8||memcmp(p,"MTrk\0\0",6))return false;
        int len=be16(p+6);p+=8;if(end-p<len)return false;
        uint8_t *limit=p+len,run=0;uint32_t t=0;bool done=false;
        while(p<limit){
            int d=vlq(&p,limit);
            if(d<0||p==limit||t+d>0x0fffffff)return false;
            t+=d;
            unsigned st=*p>=128?*p++:run;
            if(!st)return false;
            Event e={t,st,0,0,tr};
            if(st<240){
                run=st;if(limit-p<length_of(st))return false;
                e.a=*p++;if(length_of(st)==2)e.b=*p++;
                if((e.a|e.b)&128)return false;
            }else{
                run=0;
                if(st!=255&&st!=240&&st!=247)return false;
                int pos=(int)(p-s->raw);
                e.a=pos>>8;e.b=pos;
                if(p==limit)return false;
                int kind=st==255?*p++:-1;
                int n=vlq(&p,limit);
                if(n<0||limit-p<n)return false;
                if(kind==47){if(n||p!=limit)return false;done=true;break;}
                if(kind==81&&(n!=3||!(p[0]|p[1]|p[2])))return false;
                p+=n;
            }
            if(insert_event(s,e)<0)return false;
        }
        if(!done)return false;
        if(t>s->end)s->end=t;
    }
    return p==end;
}
static inline void put_delta(uint8_t **p,uint32_t v){
    for(int k=21;k>0;k-=7)if(v>>k)*(*p)++=128|((v>>k)&127);
    *(*p)++=v&127;
}
// Save a merged format-0 copy. Output storage must be separate from s.
static inline int encode(Song *s,uint8_t out[MAX_FILE]){
    memcpy(out,"MThd\0\0\0\6\0\0\0\1\0\0MTrk\0\0\0\0",22);
    out[12]=s->ppq>>8;out[13]=s->ppq;
    uint8_t *p=out+22,*end=out+MAX_FILE;uint32_t last=0;
    for(int i=0;i<s->n;i++){
        Event e=s->e[i];if(end-p<7||e.t<last||e.t>0xfffffff)return 0;
        put_delta(&p,e.t-last);last=e.t;*p++=e.st;
        if(e.st<240){*p++=e.a;if(length_of(e.st)==2)*p++=e.b;}
        else{
            uint8_t *start=s->raw+e.a*256+e.b,*q=start+(e.st==255);
            int n=vlq(&q,s->raw+MAX_FILE);
            if(n<0||end-p<n+(q-start))return 0;
            memcpy(p,start,n+(q-start));p+=n+(q-start);
        }
    }
    if(end-p<7)return 0;
    put_delta(&p,s->end>last?s->end-last:0);
    *p++=255;*p++=47;*p++=0;
    int n=p-out;out[20]=(n-22)>>8;out[21]=n-22;return n;
}

// Keep independent SMF-1 tracks, even when their wire channels match.
// A zero BPM argument retains the source tempo map.
static inline bool sequence_tempo(Song *a,Event e){
    return e.st==255 && a->raw[256*e.a+e.b]==81;
}
static inline int encode_tracks(Song *a,uint8_t *out,int tracks,int bpm){
    if(tracks<1||tracks>64||(bpm&&(bpm<4||bpm>750)))return 0;
    for(int i=0;i<a->n;i++)if(a->e[i].tr>=tracks)return 0;
    // A new tempo event must also fit when this file is reopened.
    if(bpm&&a->n==MAX_EVENTS){
        bool replaces=false;
        for(int i=0;i<a->n;i++)if(sequence_tempo(a,a->e[i]))replaces=true;
        if(!replaces)return -1;
    }
    memcpy(out,"MThd\0\0\0\6\0\1\0\20\0\0",14);
    out[12]=a->ppq>>8;out[13]=a->ppq;
    uint8_t *p=out+14,*end=out+MAX_FILE;
    out[11]=tracks;
    for(int j=0;j<tracks;j++){
        if(end-p<16)return 0;
        memcpy(p,"MTrk\0\0\0\0",8);p+=8;
        uint8_t *base=p;
        if(!j&&bpm){
            int us=60000000/bpm;
            memcpy(p,"\0\xff\x51\3",4);p+=4;
            *p++=us>>16;*p++=us>>8;*p++=us;
        }
        uint32_t last=0;
        for(int i=0;i<a->n;i++){
            Event e=a->e[i];
            if(e.tr!=j||(bpm&&sequence_tempo(a,e)))continue;
            if(end-p<7||e.t<last||e.t>0x0fffffffu)return 0;
            put_delta(&p,e.t-last);last=e.t;*p++=e.st;
            if(e.st<240){
                *p++=e.a;if(length_of(e.st)==2)*p++=e.b;
            }else{
                uint8_t *start=a->raw+256*e.a+e.b,*q=start+(e.st==255);
                int n=vlq(&q,a->raw+MAX_FILE);
                if(n<0||end-p<n+(q-start))return 0;
                memcpy(p,start,n+(q-start));p+=n+(q-start);
            }
        }
        if(end-p<7)return 0;
        put_delta(&p,a->end>last?a->end-last:0);
        *p++=255;*p++=47;*p++=0;
        base[-2]=(p-base)>>8;base[-1]=p-base;
    }
    return p-out;
}
