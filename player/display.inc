// All views share the VGA8 framebuffer. Startup never waits for the monitor.
#include "release.h"
enum { DIN_FREE, DIN_TEXT, DIN_PLAYER, DIN_BOOT };
static int din_owner;
static uint64_t mirror_after;
static bool pending_text;
static uint8_t saved_text[24][40];

void din_release(void){
    if(din_owner){vga_stop();din_owner=DIN_FREE;}
    pending_text=false;
}

void din_boot(void){
    if(!vga_start(31))return;
    din_owner=DIN_BOOT;
    mirror_after=time_us_64()+5000000ull;
    banner_coloured(2,"picoMIDI","VGA8",7,4);
    banner_coloured(6,"  FIRMWARE","v" DIN_VERSION,7,0);
    line(9,6, "      RELEASE       " DIN_RELEASE_DATE "    /    " DIN_EDITION,false);
    line(11,7,"      PLATFORM      Atari XE / XEGS    +    Raspberry Pi Pico 2 W",false);
    line(13,7,"      VIDEO         640 x 480    /    8 colours",false);
    line(15,7,"      MIDI          DIN IN    /    OUT 1    /    OUT 2 THRU option",false);
    line(17,7,"      HOST          Atari SIO    /    19200 baud",false);
    line(20,3,"      STORAGE       VGA ready  /  Checking SD card...",false);
    line(24,6,"      New in this release    Standalone VGA without SD",false);
    banner_coloured(27,"BW-DOS 1.5","royedmund/picoMIDI",7,4);
}
// A missing SPI response cannot distinguish an empty slot from a wiring fault.
// Only allow cardless trial confirmation after VGA starts. Keep the updater's
// core and ROM checks and the normal rejection of invalid boot images.
bool din_storage(bool mounted,bool fault,bool unavailable){
    if(din_owner!=DIN_BOOT)return mounted||fault;
    if(fault)line(20,3,"      STORAGE       Disk recovery required",false);
    else if(mounted)line(20,2,"      STORAGE       SD mounted",false);
    else if(unavailable){
        line(20,3,"      STORAGE       SD card absent or not responding",false);
        line(22,7,"      VGA READY     Power off, insert card and restart for BW-DOS",false);
    }else line(20,3,"      STORAGE       Mount failed - check SD format and PICOHD.IMG",false);
    return mounted||fault||unavailable;
}
static void text_row(unsigned row,const uint8_t *data,bool mirror){
    for(int i=0;i<40;i++){
        uint8_t code=data[i];
        if(!mirror)code=(code>=32&&code<127)?code-32:0;
        // Screen codes 64..95 are Atari graphics, not DEC graphics.
        else if((code&127)>=64&&(code&127)<96)code=(code&128)|14;
        cell(row+3,i+20,code,mirror?7:row==0?15:row==2?3:row==7?6:7);
    }
}
void din_show(unsigned row,const uint8_t *data,bool mirror){
    int wanted=mirror?DIN_TEXT:DIN_PLAYER;
    if(mirror){
        if(data!=saved_text[row])memcpy(saved_text[row],data,40);
        if(din_owner==DIN_BOOT && time_us_64()<mirror_after){
            pending_text=true;
            return;
        }
    }
    if(din_owner!=wanted){
        if(din_owner==DIN_BOOT){
            blank_frame(); // keep sync locked during handover
            pending_text=false;
        }else{
            din_release();
            if(!vga_start(31))return;
        }
        din_owner=wanted;
        if(mirror){
            for(unsigned i=0;i<24;i++)text_row(i,saved_text[i],true);
            return;
        }
    }
    text_row(row,data,mirror);
}
void din_boot_poll(void){
    if(pending_text && time_us_64()>=mirror_after)
        din_show(0,saved_text[0],true);
}
