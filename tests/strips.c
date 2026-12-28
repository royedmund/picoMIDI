#include <assert.h>
#include <stdint.h>
#include <stdbool.h>
static uint32_t pixels[480][80];
#define DIRECT 0
static unsigned rgb111(unsigned c){return ((c>>2)&1)|((c>>4)&2)|((c>>5)&4);}
static unsigned encode8(unsigned col,unsigned mask,unsigned ink,unsigned paper){
    (void)col;unsigned w=0;
    for(unsigned i=0;i<8;i++)w|=((mask>>i)&1?ink:paper)<<(3*i);
    return w;
}
#include "gfx.inc"
static void cell(unsigned r,unsigned c,uint8_t a,unsigned b){(void)r;(void)c;(void)a;(void)b;}
int main(void){
    uint8_t p[84]={0};
    for(int c=0;c<256;c++){
        p[8]=c;assert(vga_gfx_draw(0,p));
        assert(pixels[479][79]==encode8(79,255,rgb111(c),0));
    }
    p[8]=0;
    for(int i=0;i<60;i++){p[0]=i;assert(vga_gfx_draw(9,p));}
    assert(pixels[240][54]==0 && pixels[0][0]!=0);
    p[0]=60;assert(!vga_gfx_draw(9,p));
    p[0]=0;p[83]=1;assert(!vga_gfx_draw(9,p));
}
