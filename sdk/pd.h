// Pico display packet v1. Wire offsets, never a native C struct.
// All producers use pd_init before adding text and optional activity.
#pragma once
#include <stdint.h>
#include <stdbool.h>
#include <string.h>
enum { PD_SIZE=64, PD_TEXT=8, PD_BARS=48, PD_ROWS=24, PD_COLS=40,
       PD_ACTIVITY=1, PD_STOPPING=2, PD_EXIT=4, PD_GM=0xe1, PD_DIN=0xa1, PD_EDITOR=0xe2, PD_BEAT=0xe3, PD_LIVE=0xe4, PD_GUI=0xe5, PD_DESK=0xe6, PD_PAD=0xe7, PD_TRACK=0xf0, PD_FB=0xf1 };
static inline void pd_init(uint8_t *p,unsigned service,unsigned row,unsigned flags){
    memset(p,0,PD_SIZE);
    p[0]='P';p[1]='D';p[2]=1;p[3]=service;p[4]=row;p[5]=flags;
}
// Printable ASCII to Atari screen codes. Set bit 7 to reverse the row.
// A supplied 40-byte fixed width string needs no extra terminator.
static inline void pd_text(uint8_t *p,const char *s,bool inverse){
    for(unsigned i=0;i<PD_COLS;i++){
        unsigned c=*s?(unsigned char)*s++:32;
        unsigned code=c<32||c>126?0:c<96?c-32:c;
        p[PD_TEXT+i]=code|(inverse?128:0);
    }
}
