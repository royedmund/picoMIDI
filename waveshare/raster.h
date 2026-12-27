#pragma once
#include <stdint.h>
// GP10..15 in bit order. GP13 stays disconnected from PIO.
enum { RED=1, GREEN=2, BLUE=4, VS=16, HS=32, WORDS=11, ROWS=525 };
static uint32_t raster[ROWS][WORDS];

static uint32_t span(unsigned pins, unsigned pixels) {
    // Two OUTs and X+1 jumps at 126 MHz. Five cycles per pixel.
    return pins | ((pixels*5u-3u)<<6);
}

static void draw(void) {
    const unsigned colours[]={7,3,6,2,5,1,4,0};
    for(unsigned y=0;y<ROWS;y++){
        uint32_t *line=raster[y];
        unsigned v=(y>=490 && y<492)?0:VS;
        for(unsigned i=0;i<8;i++){
            unsigned rgb=y>=480 ? 0 : (y<8 || y>=472 ? 7 : colours[i]);
            line[i]=span(v|HS|rgb,80);
        }
        line[8]=span(v|HS,16);
        line[9]=span(v,96);
        line[10]=span(v|HS,48);
    }
}
