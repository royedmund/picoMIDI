#include <assert.h>
#include <stdio.h>
#include "raster.h"
int main(void){
    draw();
    const unsigned bar[]={7,3,6,2,5,1,4,0};
    for(unsigned y=0;y<525;y++){
        unsigned tick=0;
        for(unsigned i=0;i<WORDS;i++){
            unsigned w=raster[y][i];
            for(unsigned n=(w>>6)+3;n;n--,tick++){
                unsigned x=tick/5;
                unsigned rgb=x>=640 || y>=480 ? 0 : y<8 || y>=472 ? 7 : bar[x/80];
                assert((w&15)==rgb);
                assert(!!(w&32)==(x<656 || x>=752));
                assert(!!(w&16)==(y<490 || y>=492));
            }
        }
        assert(tick==4000);
    }
    puts("All 2,100,000 clocks verified");
}
