#include <assert.h>
#include "pattern.h"
int main(void){
    unsigned vs=0;
    for(unsigned y=0;y<525;y++){
        unsigned hs=0;
        if(!(sample_at(0,y)&V))vs++;
        for(unsigned x=0;x<100;x++){
            unsigned s=sample_at(x,y);
            if(!(s&H))hs++;
            assert(!(s&0xc8));
            if(x>=80||y>=480)assert(!(s&7));
            assert(!!(s&V)==(y<490||y>=492));
            assert(!!(s&H)==(x<82||x>=94));
        }
        assert(hs==12);
    }
    assert(vs==2);
    unsigned colours=0;
    for(unsigned i=5;i<80;i+=10)colours|=1u<<(sample_at(i,100)&7);
    assert(colours==255);
}
