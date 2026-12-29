// Shared modal panel for existing keyboard-driven applications. Key codes
// follow the Atari CH matrix (https://www.atariwiki.org/wiki/Wiki.jsp?page=CH).
#pragma once
#include "desktop.h"
enum { PAD_HEIGHT=176 };
typedef struct { Gui g; uint32_t saved[PAD_HEIGHT*80]; } uiKeypad;
_Static_assert(sizeof(uiKeypad)<=65536,"keypad exceeds codec scratch");
static const uint8_t scan[]={
    31,30,26,24,29,27,51,53,48,50,54,55,
    47,46,42,40,45,43,11,13,8,10,14,15,
    63,62,58,56,61,57,1,5,0,12,6,7,
    23,22,18,16,21,35,37,44,33,52,28,255
};
// Shortcut buttons return exactly the same key as the physical keyboard.
// Do not synthesize file writes, mode changes or a stream of commands.
typedef struct {const char *name;uint8_t code;} uiShortcut;
static inline const uiShortcut *padTools(unsigned id){
    static const uiShortcut nav[]={{"Up",14},{"Down",15},{"Enter",12},{"Esc",28}};
    static const uiShortcut gm[]={{"Files",44},{"Play",10},{"Stop",22},{"Mute",37}};
    static const uiShortcut multi[]={{"Play",10},{"Stop",22},{"Random",40},{"Loop",0}};
    static const uiShortcut clip[]={{"Play",10},{"Stop",22},{"Next",35},{"Loop",0}};
    static const uiShortcut term[]={{"Tab",44},{"Space",33},{"Enter",12},{"Back",52}};
    if(id==4)return gm;
    if(id==5)return multi;
    if(id==8||id==9)return clip;
    if(id>=32&&id<=35)return term;
    return nav;
}
static inline void padPaint(Gui *g,unsigned id,unsigned (*font)(unsigned,unsigned)){
    static const char *keys[]={
        "1","2","3","4","5","6","7","8","9","0","<",">",
        "Q","W","E","R","T","Y","U","I","O","P","- Up","= Dn",
        "A","S","D","F","G","H","J","K","L","Enter","+ L","* R",
        "Z","X","C","V","B","N","M","Tab","Space","Back","Esc","Close"
    };
    _Static_assert(sizeof keys/sizeof *keys==sizeof scan,"inconsistent keyboard");
    g->font=font;g->mouse.height=PAD_HEIGHT-15;
    g->mouse.status.Y=90;
    box(g,0,0,640,PAD_HEIGHT,0);
    label(g,8,6,3,apps[id-1].name);
    label(g,92,6,7,"Select a key");
    const uiShortcut *tools=padTools(id);
    for(int i=0;i<4;i++)uiButton(g,(Hit){212+i*106,2,101,25,49+i},tools[i].name,2);
    for(int i=0;i<48;i++)
        uiButton(g,(Hit){8+i%12*52,30+i/12*36,49,32,i+1},keys[i],i==47?3:i%12>=10||i>=43?6:4);
}
