#define HOST_VIDEO
#include "vga.c"
#include <assert.h>
bool vga_start(unsigned cmd){return false;}
void vga_stop(void){}
int main(void){
    init_frame(30);
    const unsigned expected[]={7,3,6,2,5,1,4,0};
    for(unsigned i=0;i<80;i++)
        assert(pixels[200][i]==(expected[i/10] | 0x15550000u | (i==79?0xc0000000u:0x80000000u)));
    for(unsigned y=0;y<525;y++){
        unsigned vs=y!=490 && y!=491;
        assert(syncs[y]==((2|vs)|(vs<<2)|((2|vs)<<4)|((y<480)<<6)|(99u<<7)));
    }
    puts("VGA740 original colour bars and 525 sync words passed");
}
