#pragma once
#include "ui_demo.h"
#include "desktop.h"
#include "sd_midi.h"
typedef struct {
    uint8_t device[16];
    int channel[16],solo,bpm,grid,source,sync;
    uint32_t left,right;
    bool filter,punch,override,waiting;
} TrackSettings;
typedef struct {
    TrackSettings track,prior;
    uint16_t presets[3],counts[16];
    uint8_t steps[16],accents[16];
    uint32_t pageStart;
    uint8_t held[128];
    int voices;
    uint32_t tickPhase;

    struct {
        uint8_t part,page,raw[5][8],known[5],pad,learn,mmc;
        uint16_t map[22],candidate[22];
        bool kit,sustain,save,loaded,lcd;
        char label[32];
        uint8_t pos;
        uint64_t due;
    } fb;
    Song banks[2]; Library files; Gui g; uiDemo demo; uiDesktop desk;
    int pending,lastcmd,bank,service,ch,vel,duration,base,step,pitch,unit,sel,cc,program[16],mute;
    int row,head,tail,idx,tempo,confirm;
    uint32_t cursor,play,limit;
    uint64_t next_frame;unsigned last_step;bool status_dirty;
    uint64_t last,remain,usb_due;
    uint8_t controls[8],slider,lastnote;
    uint8_t fifo[512],bars[16];
    bool sc,sc_custom,monitoring,playing,record,dirty,browser,changed,undo,loop;
    uint16_t backing; // GM channels actually sounded since the last stop
    char name[13];const char *msg;
} Studio;
_Static_assert(sizeof(Studio)<=65536,"Studio exceeds player buffer");
Studio *studio_claim(void);
