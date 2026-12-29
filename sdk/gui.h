// Shared VGA widgets. Supply the current scanout and glyph function.
// Hit boxes use the same bounds for drawing and pointer events.
#pragma once
#include "ui_mouse.h"
typedef struct {int x,y,w,h,key;} Hit;
typedef enum {uiButtonType,uiSliderType,uiListType,uiPaintType,uiTitleType,uiKnobType} uiKind;
typedef struct {Hit h;uiKind kind;int range;} uiControl;
typedef struct {int accent,paper,ink,selection;} uiTheme;
typedef struct {
    // 30 rows of scratch reuse the inactive terminal cache. Only copy
    // completed words to scanout, never the intermediate clear/fills.
    uint32_t *strip;int top;bool wide;
    uint32_t *fb;unsigned (*font)(unsigned,unsigned);
    uiControl items[52];int count,focus,capture,originX,originY;
    uiMouse mouse;uiTheme theme;
    int px,py;bool drawn;uint8_t under[12*16];
} uiApp;
typedef uiApp Gui;
typedef struct {int key,value,x,y;uiEvent raw;} uiAction;
static inline void uiInit(uiApp *g,uint32_t *pixels,unsigned (*glyph)(unsigned,unsigned)){
    memset(g,0,sizeof *g);g->fb=pixels;g->font=glyph;
    g->theme=(uiTheme){6,0,7,3};setupAbsolutePositioner(&g->mouse,640,480);
}
// Logical hit geometry stays identical at both timings. Each native
// row is 80 words, with 8 or 10 real RGB pixels in each DMA word.
static inline int uiScale(Gui *g,int v){return g->wide?v*5/4:v;}
static inline void nativeBox(Gui *g,int x,int y,int w,int h,unsigned c){
    int r=x+w,b=y+h;if(r>uiScale(g,640))r=uiScale(g,640);if(b>uiScale(g,480))b=uiScale(g,480);
    if(x<0)x=0;
    if(y<0)y=0;
    if(g->strip){
        if(y<g->top)y=g->top;
        if(b>g->top+30)b=g->top+30;
    }
    if(x>=r||y>=b)return;
    for(;y<b;y++){
        uint32_t *row=g->strip?g->strip+80*(y-g->top):g->fb+80*y;
        for(int a=x;a<r;){
            if(g->wide){
                if(a%10==0&&a+10<=r){row[a/10]=0x9249249u*c;a+=10;}
                else{int k=3*(a%10);row[a/10]=(row[a/10]&~(7u<<k))|(c<<k);a++;}
            }else if(!(a&7)&&a+8<=r){row[a/8]=0x249249u*c;a+=8;}
            else{int k=3*(a&7);row[a/8]=(row[a/8]&~(7u<<k))|(c<<k);a++;}
        }
    }
}
static inline void box(Gui *g,int x,int y,int w,int h,unsigned c){
    int l=uiScale(g,x),t=uiScale(g,y);
    nativeBox(g,l,t,uiScale(g,x+w)-l,uiScale(g,y+h)-t,c);
}
static inline void label(Gui *g,int x,int y,int c,const char *text){
    if(g->strip&&(uiScale(g,y+16)<=g->top||uiScale(g,y)>=g->top+30))return;
    for(;*text&&x<640;text++,x+=8){
        unsigned ch=(unsigned char)*text;
        if(ch<=32||ch>126)continue;
        for(int j=0;j<16;j++){
            unsigned bits=g->font(ch-32,j);
            for(int k=0;k<8;k++)if((bits>>k)&1){
                // Preserve whole pixel stems, independent of label origin.
                int left=uiScale(g,x)+uiScale(g,k),top=uiScale(g,y)+uiScale(g,j);
                nativeBox(g,left,top,uiScale(g,k+1)-uiScale(g,k),uiScale(g,j+1)-uiScale(g,j),c);
            }
        }
    }
}
// Draw back to front. Last registered wins hit testing. Stable nonzero IDs
// preserve capture while the application repaints between two USB reports.
static inline void uiRegister(uiApp *g,Hit h,uiKind kind,int range){
    if(h.w>0&&h.h>0&&g->count<52)g->items[g->count++]=(uiControl){h,kind,range};
}
static inline void uiFrame(uiApp *g,Hit h,const char *caption){
    box(g,h.x,h.y,h.w,h.h,g->theme.accent);
    box(g,h.x+1,h.y+21,h.w-2,h.h-22,g->theme.paper);
    label(g,h.x+6,h.y+2,g->theme.paper,caption);
    if(h.key)uiRegister(g,(Hit){h.x,h.y,h.w,21,h.key},uiTitleType,0);
}
static inline void uiButton(uiApp *g,Hit h,const char *text,int colour){
    uiRegister(g,h,uiButtonType,0);
    box(g,h.x,h.y,h.w,h.h,colour);
    label(g,h.x+4,h.y+(h.h-16)/2,colour==4?7:0,text);
    if(g->focus==h.key)box(g,h.x,h.y+h.h-2,h.w,2,g->theme.selection);
}
static inline void uiSwitch(uiApp *g,Hit h,const char *text,bool on){
    uiButton(g,h,text,on?2:4);box(g,h.x+h.w-10,h.y+5,5,h.h-10,on?7:0);
}
static inline void uiLevelBar(uiApp *g,Hit h,int value,int max,int colour){
    box(g,h.x,h.y,h.w,h.h,4);
    if(max>0)box(g,h.x,h.y,h.w*uiLimit(value,0,max)/max,h.h,colour);
}
static inline void uiSlider(uiApp *g,Hit h,int value,int max,int colour){
    if(h.w<2||max<=0)return;
    uiRegister(g,h,uiSliderType,max);uiLevelBar(g,h,value,max,colour);
    box(g,h.x+(h.w-4)*uiLimit(value,0,max)/max,h.y,4,h.h,7);
}
static inline void uiListBox(uiApp *g,Hit h,const char *rows,int stride,int count,int selected){
    uiRegister(g,h,uiListType,count);
    for(int i=0;i<count&&i<h.h/20;i++){
        int y=h.y+i*20;
        box(g,h.x,y,h.w,20,i==selected?4:0);label(g,h.x+6,y+2,7,rows+i*stride);
    }
}
static inline void uiPaintBox(uiApp *g,Hit h){uiRegister(g,h,uiPaintType,0);}
static inline void uiModal(uiApp *g){g->count=0;g->capture=g->focus=0;}
static inline int uiHit(uiApp *g,int x,int y){
    for(int i=g->count-1;i>=0;i--){
        Hit h=g->items[i].h;
        if(x>=h.x&&x<h.x+h.w&&y>=h.y&&y<h.y+h.h)return h.key;
    }
    return 0;
}
static inline bool uiDispatch(uiApp *g,uiEvent e,uiAction *a){
    if(e.id==UIEVT_CANCEL){g->capture=0;return false;}
    MouseEventInfo m=e.params.mouse;
    int x=m.status.X,y=m.status.Y,under=uiHit(g,x,y);
    if(e.id==UIEVT_MOUSEBUTTONDOWN&&m.changedButton==1){
        g->focus=g->capture=under;g->originX=x;g->originY=y;
    }
    int id=g->capture?g->capture:under;
    bool held=g->capture!=0;
    if(e.id==UIEVT_MOUSEBUTTONUP&&m.changedButton==1)g->capture=0;
    for(int i=g->count-1;i>=0;i--){
        uiControl c=g->items[i];Hit h=c.h;if(h.key!=id)continue;
        *a=(uiAction){id,0,x-h.x,y-h.y,e};
        if(e.id==UIEVT_MOUSEWHEEL){a->value=m.status.wheelDelta;return true;}
        if(c.kind==uiPaintType)return e.id==UIEVT_MOUSEBUTTONDOWN||(e.id==UIEVT_MOUSEMOVE&&held);
        if(!held||m.changedButton>1)return false;
        if(c.kind==uiKnobType){
            a->value=g->originY-y;g->originY=y;return e.id==UIEVT_MOUSEMOVE;
        }
        if(c.kind==uiTitleType){
            a->x=x-g->originX;a->y=y-g->originY;
            g->originX=x;g->originY=y;return e.id==UIEVT_MOUSEMOVE;
        }
        if(c.kind==uiSliderType){
            a->value=uiLimit(x-h.x,0,h.w-1)*c.range/(h.w-1);
            return e.id==UIEVT_MOUSEMOVE||e.id==UIEVT_MOUSEBUTTONDOWN;
        }
        if(e.id!=UIEVT_MOUSEBUTTONUP||under!=id)return false;
        if(c.kind==uiListType){a->value=a->y/20;return a->value<c.range;}
        return true;
    }
    return false;
}
// Save only the arrow footprint. Moving an idle pointer never clears VGA.
static inline void uiPointer(uiApp *g,bool show){
    if(g->drawn){
        for(int j=0;j<16;j++)for(int i=0;i<12;i++)
            nativeBox(g,g->px+i,g->py+j,1,1,g->under[j*12+i]);
        g->drawn=false;
    }
    if(!show||!g->mouse.connected)return;
    g->px=uiScale(g,g->mouse.status.X);g->py=uiScale(g,g->mouse.status.Y);g->drawn=true;
    for(int j=0;j<16;j++)for(int i=0;i<12;i++){
        int x=g->px+i,y=g->py+j;if(x>=uiScale(g,640)||y>=uiScale(g,480))continue;
        int pack=g->wide?10:8;
        g->under[j*12+i]=(g->fb[y*80+x/pack]>>(3*(x%pack)))&7;
        if((j<=11&&i<=j)||(j>=8&&i>=j/2-2&&i<=j/2+1))
            nativeBox(g,x,y,1,1,i==0||i==j||j==11?0:7);
    }
}
// Small compound controls share uiButton's release-inside semantics.
static inline void uiCheckBox(uiApp *g,Hit h,const char *caption,bool checked){
    uiButton(g,h,"",4);box(g,h.x+4,h.y+4,14,14,7);
    box(g,h.x+6,h.y+6,10,10,0);
    if(checked)box(g,h.x+8,h.y+8,6,6,g->theme.selection);
    label(g,h.x+24,h.y+3,7,caption);
}
static inline void uiStepper(uiApp *g,Hit h,int plus,const char *value){
    uiButton(g,(Hit){h.x,h.y,24,h.h,h.key}," -",4);
    label(g,h.x+32,h.y+4,7,value);
    uiButton(g,(Hit){h.x+h.w-24,h.y,24,h.h,plus}," +",4);
}
static inline void uiProgressBar(uiApp *g,Hit h,int value,int max){
    box(g,h.x,h.y,h.w,h.h,7);
    uiLevelBar(g,(Hit){h.x+1,h.y+1,h.w-2,h.h-2,0},value,max,g->theme.accent);
}
// A knob emits relative vertical drag deltas, so models can pick their
// own resolution. Sixteen fixed pointer directions keep libm out of VGA.
static inline void uiKnob(uiApp *g,Hit h,int value,int max){
    static const int8_t dx[]={-9,-12,-14,-14,-12,-10,-6,-2,2,6,10,12,14,14,12,9};
    static const int8_t dy[]={11,7,3,-2,-6,-10,-13,-14,-14,-13,-10,-6,-2,3,7,11};
    if(max<=0||h.w<40||h.h<40)return;
    uiRegister(g,h,uiKnobType,max);
    if(g->strip&&(uiScale(g,h.y+h.h)<=g->top||uiScale(g,h.y)>=g->top+30))return;
    int x=h.x+h.w/2,y=h.y+h.h/2,k=uiLimit(value,0,max)*15/max;
    for(int i=-18;i<=18;i++)for(int j=-18;j<=18;j++){
        int r=i*i+j*j;
        if(r<=324)box(g,x+i,y+j,1,1,r>=270?g->theme.accent:4);
    }
    for(int i=0;i<=14;i++)box(g,x+dx[k]*i/14,y+dy[k]*i/14,2,2,7);
}

// Only a changed packed word is published. DMA can still cross an edit,
// but it cannot see the temporary background under any widget.
static inline unsigned uiPresentStrip(uiApp *g){
    unsigned changes=0;
    uint32_t *dst=g->fb+80*g->top;
    for(int i=0;i<2400;i++)if(dst[i]!=g->strip[i]){
        dst[i]=g->strip[i];changes++;
    }
    g->strip=NULL;
    return changes;
}
