// Small SDK example, independent of SD and MIDI. IDs above 255 leave
// every ATASCII code available as a keyboard shortcut.
#pragma once
#include "gui.h"
#include <stdio.h>
enum {GUI_TITLE=501,GUI_GAIN,GUI_TOGGLE,GUI_THEME,GUI_ABOUT,GUI_CLOSE,GUI_LIST,GUI_LOCK,GUI_KNOB};
typedef struct {int x,y,value,accent;bool on,modal,locked;MouseEventInfo event;int kind;} uiDemo;
static inline void demoInit(uiDemo *d){*d=(uiDemo){.x=74,.y=96,.value=80,.on=true};}
static inline void demoAction(uiApp *g,uiDemo *d,uiAction a){
    d->event=a.raw.params.mouse;d->kind=a.raw.id;
    if(d->modal){if(a.key==GUI_CLOSE||a.key==155){d->modal=false;uiModal(g);}return;}
    bool wheel=a.raw.id==UIEVT_MOUSEWHEEL;
    if(wheel&&a.key!=GUI_GAIN&&a.key!=GUI_LIST&&a.key!=GUI_KNOB)return;
    switch(a.key){
    case GUI_KNOB:d->value=uiLimit(d->value+a.value*(wheel?4:1),0,127);break;
    case GUI_LOCK:d->locked=!d->locked;break;
    case GUI_TITLE:if(d->locked)break;d->x=uiLimit(d->x+a.x,0,140);d->y=uiLimit(d->y+a.y,60,164);break;
    case GUI_GAIN:d->value=uiLimit(wheel?d->value+4*a.value:a.value,0,127);break;
    case '<':d->value=uiLimit(d->value-4,0,127);break;
    case '>':d->value=uiLimit(d->value+4,0,127);break;
    case ' ':case GUI_TOGGLE:d->on=!d->on;break;
    case GUI_LIST:d->accent=wheel?uiLimit(d->accent-a.value,0,3):a.value;break;
    case 'T':case GUI_THEME:d->accent=(d->accent+1)%4;break;
    case 'I':case GUI_ABOUT:d->modal=true;uiModal(g);break;
    }
}
static inline void demoStatus(uiApp *g){
    char status[80];int c=g->theme.accent;box(g,0,34,640,16,0);
    MouseStatus m=g->mouse.status;
    snprintf(status,sizeof status,"%s   X %03d   Y %03d     L %d   M %d   R %d     Wheel %d     Lost %u",
        g->mouse.connected?"USB mouse":"No mouse",m.X,m.Y,m.buttons.left,m.buttons.middle,m.buttons.right,m.wheelDelta,g->mouse.drops);
    label(g,14,34,c,status);
}
static inline void demoPaint(uiApp *g,uiDemo *d){
    static const char options[][12]={"Cyan","Yellow","Green","Magenta"};
    g->theme.accent=(int[]){6,3,2,5}[d->accent];
    int c=g->theme.accent,x=d->x,y=d->y;char status[80];
    g->count=0;box(g,0,0,640,480,0);
    box(g,0,0,640,26,4);label(g,12,5,7,"picoMIDI   /   VGA GUI LAB");label(g,390,5,7,g->wide?"H   800 x 600   RGB111":"H   640 x 480   RGB111");
    demoStatus(g);
    uiFrame(g,(Hit){x,y,500,272,GUI_TITLE}," Controls                                  Drag here to move");
    label(g,x+18,y+40,7,"Level");snprintf(status,sizeof status,"%03d",d->value);
    label(g,x+286,y+40,c,status);
    uiKnob(g,(Hit){x+268,y+60,48,48,GUI_KNOB},d->value,127);
    uiSlider(g,(Hit){x+18,y+64,230,18,GUI_GAIN},d->value,127,c);
    label(g,x+18,y+104,7,"Output meter");
    uiLevelBar(g,(Hit){x+18,y+128,300,12,0},d->on?d->value:0,127,2);
    uiSwitch(g,(Hit){x+18,y+168,132,26,GUI_TOGGLE},d->on?"Enabled":"Disabled",d->on);
    label(g,x+350,y+40,7,"Accent");
    uiListBox(g,(Hit){x+350,y+64,128,80,GUI_LIST},(const char*)options,12,4,d->accent);
    uiButton(g,(Hit){x+350,y+168,128,26,GUI_THEME},"Next colour",c);
    uiButton(g,(Hit){x+350,y+224,128,26,GUI_ABOUT},"About",c);
    uiCheckBox(g,(Hit){x+168,y+168,150,26,GUI_LOCK},"Lock frame",d->locked);
    uiStepper(g,(Hit){x+18,y+224,118,26,'<'},'>',status);
    uiProgressBar(g,(Hit){x+168,y+231,150,12,0},d->value,127);
    label(g,12,454,7,"< > level   SPACE enable   T theme   I about   RETURN close   ESC exit");
    if(d->modal){
        g->count=0;uiFrame(g,(Hit){126,162,388,142,0}," About VGA GUI");
        label(g,146,200,7,"USB mouse and Atari keyboard over SIO");
        label(g,146,222,7,"No MIDI messages sent by this demo.");
        uiButton(g,(Hit){388,260,104,26,GUI_CLOSE},"Close",c);
    }
}
