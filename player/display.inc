// All views share the VGA8 framebuffer. Startup never waits for the monitor.
#include "release.h"
enum { DIN_FREE, DIN_BOOT, DIN_GM };
static int din_owner;
static uint32_t sio_frames;
static uint8_t boot_video;
static bool boot_mounted,boot_fault,boot_unavailable;
static int boot_slot=-1;
static const char *boot_reason;

uint8_t din_boot_status(void){return boot_video;}


void din_release(void){
    if(din_owner){vga_stop();din_owner=DIN_FREE;}
}

static void draw_home(void){
    din_owner=DIN_BOOT;
    blank_frame();
    // Match the WaveBars colour order. Screen code 128 inverts a space.
    static const uint8_t bars[]={7,3,6,2,5,1,4,0};
    for(unsigned x=0;x<80;x++)cell(4,x,128,bars[x/10]);
    banner_coloured(2,"picoMIDI","VGA8",7,4);
    banner_coloured(6,"  FIRMWARE","v" DIN_VERSION,7,0);
    line(9,6, "      RELEASE       " DIN_RELEASE_DATE "    /    " DIN_EDITION,false);
    line(11,7,"      PLATFORM      Atari XE / XEGS    +    Raspberry Pi Pico 2 W",false);
    line(13,7,"      VIDEO         640 x 480    /    RGB111    /    GP10 11 12 14 15",false);
    line(15,7,"      MIDI          DIN IN    /    OUT 1    /    OUT 2 THRU option",false);
    line(17,7,"      HOST          Atari SIO    /    19200 baud",false);
    line(18,7,"      VALID FRAMES  00000000    Last device / command (hex)  -- / --",false);
    line(20,3,"      STORAGE       VGA ready  /  Checking SD card...",false);
    line(24,6,"      VGA READY     Waiting for Atari display request",false);
    banner_coloured(27,"BW-DOS 1.5","royedmund/picoMIDI",7,4);
}
// Never take over an application's display. Retry only during cold start.
void din_boot(void){
    if(din_owner!=DIN_FREE||active)return;
    sio_frames=0;
    if(vga_start(31)){
        boot_video=1;
        draw_home();
    }else{
        unsigned fault=vga_failure();
        boot_video=fault>=0x10?3:fault==2?4:fault==4?5:6;
    }
}
// A missing SPI response cannot distinguish an empty slot from a wiring fault.
// Only allow cardless trial confirmation after VGA starts. Keep the updater's
// core and ROM checks and the normal rejection of invalid boot images.
bool din_storage(bool mounted,bool fault,bool unavailable){
    boot_mounted=mounted;boot_fault=fault;boot_unavailable=unavailable;
    if(din_owner!=DIN_BOOT)return mounted||fault;
    if(fault)line(20,3,"      STORAGE       Disk recovery required",false);
    else if(mounted)line(20,2,"      STORAGE       SD mounted",false);
    else if(unavailable){
        line(20,3,"      STORAGE       SD card absent or not responding",false);
        line(22,7,"      BW-DOS        Power off, insert card and restart",false);
    }else line(20,3,"      STORAGE       Mount failed - check SD format and PICOHD.IMG",false);
    return mounted||fault||unavailable;
}
// Called only after a complete SIO command passes its checksum.
// Touch only the digits to keep command response latency low.
static void boot_hex(unsigned col,uint32_t value,unsigned digits){
    while(digits){
        unsigned nibble=value&15;
        --digits;
        cell(18,col+digits,(nibble<10?'0'+nibble:'A'+nibble-10)-32,7);
        value>>=4;
    }
}
void din_boot_frame(uint8_t device,uint8_t command){
    if(din_owner!=DIN_BOOT)return;
    boot_hex(20,++sio_frames,8);
    boot_hex(61,device,2);
    boot_hex(66,command,2);
}
void din_slots(int slot,const char *status){
    boot_slot=slot;boot_reason=status;
    if(din_owner!=DIN_BOOT)return;
    line(21,7,slot==0?"      FLASH         Active A":
              slot==1?"      FLASH         Active B":"      FLASH         No confirmed slot",false);
    line(23,6,"      PICOUPD",false);
    for(unsigned i=0;i<60 && status[i];i++)
        cell(23,20+i,status[i]-32,status[0]=='R'?2:3);
}
// Reuse the live raster when leaving the GM player. Native apps still have
// their own release path, so a request for the console never recurses.
void din_home(void){
    if(din_owner!=DIN_GM)return;
    draw_home();
    din_storage(boot_mounted,boot_fault,boot_unavailable);
    if(boot_reason)din_slots(boot_slot,boot_reason);
    boot_hex(20,sio_frames,8);
}

// After core 1 and storage startup, check for progress in both DMA streams.
// Sample for longer than vertical blanking. Do not disturb a running signal.
void din_boot_check(void){
    if(din_owner==DIN_BOOT&&scan_running())return;
    if(din_owner==DIN_BOOT)din_release();
    if(din_owner!=DIN_FREE||active)return;
    din_boot();
    if(din_owner==DIN_BOOT){
        if(scan_running())boot_video=2;
        else{din_release();boot_video=7;}
    }
}
void gm_line(unsigned row,unsigned colour,const char *s){
    if(din_owner!=DIN_GM){
        if(din_owner==DIN_BOOT)blank_frame();
        else if(!vga_start(31))return;
        din_owner=DIN_GM;
        banner_coloured(0,"picoMIDI  /  PLAYER","DIN 01",7,4);
        line(7,2,"      IN    OUT   PART      GM    INSTRUMENT         VELOCITY            LIVE",false);
    }
    line(row,colour,s,false);
}
