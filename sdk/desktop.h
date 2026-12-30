// App numbers are shared with the local BW-DOS allowlist. The Pico never
// sends executable names or commands across the wire.
#pragma once
#include "gui.h"
typedef struct { int id,group; const char *dir,*name,*help; } uiEntry;
static const uiEntry apps[]={
#define APP(n,g,d,c,h) {n,g,#d,#c,h},
#include "apps.def"
#undef APP
};
enum { APP_COUNT=sizeof apps/sizeof apps[0], GROUP=600, CHOICE=700, OPEN_APP=800 };
static const char *groups[]={"Studio","Keyboard","Synth","Network","System"};
typedef struct {int index,launch;bool confirm;} uiDesktop;
static inline void deskKey(uiDesktop *d,int k){
    if(!k||d->launch)return;
    int i=d->index,g=apps[i].group;
    bool armed=d->confirm;d->confirm=false;
    if(k==155||k==OPEN_APP){
        if((apps[i].id==44||apps[i].id==20)&&!armed)d->confirm=true;
        else d->launch=apps[i].id;
        return;
    }
    if(k>=CHOICE&&k<CHOICE+APP_COUNT)i=k-CHOICE;
    if(k>='1'&&k<='5')k=GROUP+k-'1';
    if(k==30||k=='+')k=GROUP+(g+4)%5;
    if(k==31||k=='*'||k==127||k==9)k=GROUP+(g+1)%5;
    if(k>=GROUP&&k<GROUP+5)for(i=0;i<APP_COUNT&&apps[i].group!=k-GROUP;i++){}
    // App IDs are append-only, so groups need not be contiguous.
    int step=(k=='-'||k==28)?-1:(k=='='||k==29)?1:0;
    if(step)for(int j=i+step;j>=0&&j<APP_COUNT;j+=step)
        if(apps[j].group==g){i=j;break;}
    if(i<APP_COUNT)d->index=i;
}
static inline void deskPaint(Gui *g,const uiDesktop *d){
    const uiEntry *app=&apps[d->index];
    g->count=0;box(g,0,0,640,480,0);box(g,0,0,640,30,4);
    label(g,14,7,7,"picoMIDI   /   Applications");label(g,493,7,7,"BW-DOS  1.5");
    for(int j=0;j<5;j++)uiButton(g,(Hit){12+124*j,44,118,30,GROUP+j},groups[j],j==app->group?3:6);
    int row=0;
    for(int i=0;i<APP_COUNT;i++)if(apps[i].group==app->group){
        int y=90+32*row++;
        uiButton(g,(Hit){12,y,614,29,CHOICE+i},apps[i].name,i==d->index?3:4);
        label(g,148,y+6,i==d->index?0:7,apps[i].help);
    }
    label(g,14,424,6,d->confirm?"Press Open again to confirm":"D2    /    Select a tool, then Open");
    uiButton(g,(Hit){476,415,150,32,OPEN_APP},d->confirm?"Confirm":"Open",d->confirm?3:2);
    label(g,14,458,7,"1-5 group   - = select   RETURN open   H display   ESC DOS");
}
