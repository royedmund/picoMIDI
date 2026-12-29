// The view never calls FatFs. Events go back to the owning controller,
// which requests stopped-transport file operations on core 0.
#pragma once
#include "gui.h"
#include "sd_midi.h"
enum { FILES_LIST=258 };
static inline void uiFiles(Gui *g,const Library *l){
    char page[26];
    snprintf(page,sizeof page,"PAGE %d",l->page+1);
    uiFrame(g,(Hit){8,34,624,394,0}," SD card   /   MIDI");
    label(g,16,66,6,page);
    uiButton(g,(Hit){270,62,80,24,'+'},"Previous",4);
    uiButton(g,(Hit){358,62,80,24,'*'},"Next",4);
    uiButton(g,(Hit){446,62,80,24,155},"Open",6);
    uiButton(g,(Hit){534,62,80,24,9},"Cancel",4);
    uiListBox(g,(Hit){16,96,600,320,FILES_LIST},(const char*)l->names,sizeof l->names[0],l->count,l->index);
    if(!l->count)label(g,20,100,7,"No short .MID names found");
}
