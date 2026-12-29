// Test the retained text pages with the same packed pixel layout as VGA8.
// A deterministic test font makes individual glyph lookups countable.
#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
static uint32_t previous[2400],pixels[480][80];
static unsigned calls;
static unsigned glyph(unsigned code,unsigned row){
    calls++;
    return (code+row)&255;
}
static unsigned rgb_pin(unsigned c){return c;}
static unsigned rgb111(unsigned c){return c;}
static uint32_t encode8(unsigned x,unsigned mask,unsigned ink,unsigned paper){
    uint32_t result=0;
    (void)x;
    for(unsigned i=0;i<8;i++)result|=((mask>>i)&1?ink:paper)<<(3*i);
    return result;
}
#include "../player/pages.inc"
int main(void){
    memset(pixels,255,sizeof pixels);
    pages_reset();
    for(unsigned c=0;c<8;c++)for(unsigned i=0;i<256;i++)
        assert(previous[GM_LUT+i]*c==encode8(0,i,c,0));
    page_line(false,0,7,"A\xa0");
    page_line(true,29,3,"Z");
    page_present(false);
    assert(pixels[0][0]==encode8(0,'A'-32,7,0));
    assert(pixels[0][1]==0xffffff&&pixels[479][79]==0);
    calls=0;
    page_present(false);
    assert(!calls);
    page_line(false,0,2,"A");
    page_present(false);
    assert(calls==16&&pixels[0][0]==encode8(0,'A'-32,2,0)&&!pixels[0][1]);
    for(int i=0;i<1000;i++){
        page_present(true);
        assert(!pixels[0][0]&&pixels[479][0]==encode8(0,'Z'-32+15,3,0));
        page_present(false);
        assert(pixels[0][0]&&!pixels[479][0]);
    }
    puts("PASS: VGA8 colours, stale cells, dirty glyphs and 1000 page round trips");
}
