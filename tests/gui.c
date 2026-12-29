// Use actual event queue, pointer and controls. No USB hardware required.
#include "ui_demo.h"
#include <assert.h>
static uiApp g;
static uint32_t screen[480*80],before[480*80];
static unsigned font(unsigned c,unsigned row){return c+row;}
static void report(int buttons,int x,int y,int z){
    uint8_t b[]={buttons,x,y,z};uiUSBReport(&g.mouse,b,sizeof b);
}
static uiEvent take(int id,int button){
    uiEvent e;assert(getNextEvent(&g.mouse,&e)&&e.id==id&&e.params.mouse.changedButton==button);return e;
}
int main(void){
    uiInit(&g,screen,font);uiMouse *m=&g.mouse;
    const uint8_t desc[]={5,1,9,2,161,1,5,9,117,1,149,3,129,2,117,5,149,1,129,1,
        5,1,9,48,9,49,9,56,117,8,149,3,129,6,192};
    assert(uiWheelDescriptor(desc,sizeof desc));
    assert(!uiWheelDescriptor(desc,sizeof desc-2));
    assert(!uiWheelDescriptor((uint8_t[]){0x85,1},2));
    m->connected=m->wheel=true;
    for(int j=1;j<=3;j++){
        report((int[]){0,1,4,2}[j],0,0,0);take(UIEVT_MOUSEBUTTONDOWN,j);
        report(0,0,0,0);take(UIEVT_MOUSEBUTTONUP,j);
    }
    for(int j=0;j<10;j++)report(0,127,-127,0);
    take(UIEVT_MOUSEMOVE,0);assert(m->status.X==639&&m->status.Y==0);
    report(0,0,0,-1);assert(take(UIEVT_MOUSEWHEEL,0).params.mouse.status.wheelDelta==-1);
    box(&g,0,0,640,480,3);memcpy(before,screen,sizeof screen);
    uiPointer(&g,true);uiPointer(&g,false);assert(!memcmp(before,screen,sizeof before));
    uiAction a;m->status.X=m->status.Y=10;
    uiSlider(&g,(Hit){0,0,100,20,42},64,127,3);
    report(1,0,0,0);assert(uiDispatch(&g,take(UIEVT_MOUSEBUTTONDOWN,1),&a)&&a.key==42);
    report(1,120,30,0);assert(uiDispatch(&g,take(UIEVT_MOUSEMOVE,0),&a)&&a.value==127);
    uiDisconnect(m);assert(!uiDispatch(&g,take(UIEVT_CANCEL,0),&a)&&!g.capture);
    m->connected=true;
    for(int j=0;j<34;j++)report(!(j%2),0,0,0);
    assert(m->drops==1);take(UIEVT_CANCEL,0);
    puts("PASS USB button order, wheel, bounds, cursor restore, capture, removal and overflow");
}
