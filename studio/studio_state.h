#pragma once
#include "ui_demo.h"
#include "desktop.h"
#include "sd_midi.h"
typedef struct {
    struct {
        uint8_t part,page,raw[8][4][8],known[8][4],pad;
        uint8_t learn,held[128]; uint16_t map[22],candidate[22];
        bool kit,sustain; uint8_t mmc;
    } fb;
    Song banks[2]; Library files; Gui g; uiDemo demo; uiDesktop desk;
    int pending,lastcmd,bank,service,ch,vel,duration,base,step,pitch,unit,sel,cc,program[16],mute;
    int row,head,tail,idx,tempo,confirm;
    uint32_t cursor,play,limit;
    uint64_t next_frame;unsigned last_step;bool status_dirty;
    uint64_t last,remain,usb_due;
    uint8_t controls[8],slider,lastnote;
    uint8_t fifo[512],bars[16];
    bool playing,record,dirty,browser,changed,undo,loop;
    uint16_t backing; // GM channels actually sounded since the last stop
    char name[13];const char *msg;
} Studio;
_Static_assert(sizeof(Studio)<=65536,"Studio exceeds player buffer");
Studio *studio_claim(void);
