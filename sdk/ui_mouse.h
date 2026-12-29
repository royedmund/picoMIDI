// Pico implementation of the FabGL mouse vocabulary. No PS/2 or RTOS.
// A single foreground owner drains HID events on the core that starts USB.
#pragma once
#include <stdint.h>
#include <stdbool.h>
#include <string.h>
typedef struct {bool left,middle,right;} MouseButtons;
typedef struct {
    int16_t deltaX,deltaY;int8_t deltaZ;MouseButtons buttons;
    bool overflowX,overflowY;
} MouseDelta;
typedef struct {int16_t X,Y;int8_t wheelDelta;MouseButtons buttons;} MouseStatus;
enum {UIEVT_MOUSEMOVE=1,UIEVT_MOUSEWHEEL,UIEVT_MOUSEBUTTONDOWN,UIEVT_MOUSEBUTTONUP,UIEVT_CANCEL};
typedef struct {MouseStatus status;uint8_t changedButton;} MouseEventInfo;
typedef struct {uint8_t id;struct {MouseEventInfo mouse;} params;} uiEvent;
typedef struct {
    MouseStatus status;MouseDelta delta;
    uiEvent queue[32];int width,height,head,tail;
    unsigned drops;bool connected,wheel;
} uiMouse;
static inline void setupAbsolutePositioner(uiMouse *m,int w,int h){
    memset(m,0,sizeof *m);m->width=w;m->height=h;m->status.X=w/2;m->status.Y=h/2;
}
static inline int uiLimit(int n,int lo,int hi){return n<lo?lo:n>hi?hi:n;}
static inline void uiPost(uiMouse *m,int kind,int button){
    uiEvent ev={kind,{{m->status,button}}};
    int last=(m->head+31)%32;
    if(kind==UIEVT_MOUSEMOVE&&m->tail!=m->head&&m->queue[last].id==kind){
        m->queue[last]=ev;return;
    }
    if((m->head+1)%32==m->tail){
        // Cancel a gesture instead of leaving a captured control held.
        m->drops++;m->head=m->tail=0;ev=(uiEvent){.id=UIEVT_CANCEL};
    }
    m->queue[m->head]=ev;m->head=(m->head+1)%32;
}
static inline bool getNextEvent(uiMouse *m,uiEvent *e){
    if(m->tail==m->head)return false;
    *e=m->queue[m->tail];m->tail=(m->tail+1)%32;return true;
}
static inline void uiMouseDelta(uiMouse *m,MouseDelta d){
    MouseButtons prev=m->status.buttons;m->delta=d;
    MouseStatus *p=&m->status;
    p->buttons=d.buttons;p->wheelDelta=d.deltaZ;
    p->X=uiLimit(p->X+d.deltaX,0,m->width-1);
    p->Y=uiLimit(p->Y+d.deltaY,0,m->height-1);
    if(d.deltaX||d.deltaY)uiPost(m,UIEVT_MOUSEMOVE,0);
    if(d.deltaZ)uiPost(m,UIEVT_MOUSEWHEEL,0);
    bool old[]={prev.left,prev.middle,prev.right};
    bool now[]={p->buttons.left,p->buttons.middle,p->buttons.right};
    for(int i=0;i<3;i++)if(old[i]!=now[i])
        uiPost(m,now[i]?UIEVT_MOUSEBUTTONDOWN:UIEVT_MOUSEBUTTONUP,i+1);
}
static inline void uiUSBReport(uiMouse *m,const uint8_t *b,unsigned n){
    if(n<3||!m->connected)return;
    MouseDelta d={(int8_t)b[1],(int8_t)b[2],m->wheel&&n>=4?(int8_t)b[3]:0,
                  {b[0]&1,b[0]&4,b[0]&2},false,false};
    uiMouseDelta(m,d);
}
static inline void uiDisconnect(uiMouse *m){
    m->tail=m->head=0;m->connected=m->wheel=false;
    m->status.buttons=(MouseButtons){0};m->status.wheelDelta=0;
    uiPost(m,UIEVT_CANCEL,0);
}
// Report mode is opt-in only for an unnumbered, byte-aligned, relative
// mouse with X, Y and wheel. Everything else stays in boot protocol.
static inline bool uiWheelDescriptor(const uint8_t *p,unsigned n){
    unsigned page=0,size=0,count=0,bits=0,axes=0;
    bool buttons=false,wheel=false;
    for(unsigned i=0;i<n;){
        unsigned tag=p[i++],len=tag&3;if(len==3)len=4;
        if(tag==254||len>n-i)return false;
        unsigned v=0;for(unsigned j=0;j<len;j++)v|=(unsigned)p[i++]<<(8*j);
        switch(tag&252){
        case 4:page=v;break;
        case 116:size=v;break;
        case 148:count=v;break;
        case 132:case 164:case 180:return false; // report ID or global push/pop
        case 8:if(page==1&&axes<0x10000)axes=(axes<<8)|v;break;
        case 128:
            if(!count||count>32||!size||size>32)return false;
            if(!bits&&page==9&&size==1&&count>=3&&count<=8&&!(v&1))buttons=true;
            if(bits==8&&size==8&&count==3&&axes==0x303138&&(v&7)==6)wheel=true;
            bits+=size*count;axes=0;break;
        case 160:case 192:axes=0;break;
        }
    }
    return buttons&&wheel&&bits==32;
}
