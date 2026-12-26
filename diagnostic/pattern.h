#pragma once
#include <stdint.h>
// One byte represents eight horizontal pixels. Bits 3, 6 and 7 do not
// reach pads. GP13, GP16 and GP17 keep their reset mux and direction.
enum { COLS=100, LINES=525, V=16, H=32 };
static uint8_t sample_at(unsigned x,unsigned y){
    static const uint8_t bars[]={7,3,6,2,5,1,4,0};
    unsigned sync=(x>=82&&x<94?0:H)|(y>=490&&y<492?0:V);
    unsigned rgb=0;
    if(x<80 && y<480){
        if(y<384)rgb=bars[x/10];
        else if(y<416)rgb=1;
        else if(y<448)rgb=2;
        else rgb=4;
        if(!x||x==79||y<8||y>=472)rgb=7;
    }
    return sync|rgb;
}
