// Called once on core 0 after fw_boot_accept, before processing SIO.
// Reuse the updater's ROM checks without arming a write or changing target.
#include "din.h"
// Low nibble of FWUP byte 15. Zero is reserved for older firmware.
static uint8_t slot_status;
void din_check_slots(void){
    boot_info_t info={0};
    uint32_t unused;
    if(!rom_get_boot_info(&info)){
        slot_status=1;din_slots(-1,"OFF / boot info unavailable");
        return;
    }
    if(info.partition!=0 && info.partition!=1){
        slot_status=2;din_slots(-1,"OFF / outside A or B");
        return;
    }
    const char *status;
    if(!ATARI_UPDATE_FLASH){slot_status=3;status="OFF / disabled in build";}
    else if(rom_get_b_partition(0)!=1){slot_status=4;status="OFF / A-B pair missing";}
    else if(!boot_ok){slot_status=5;status="OFF / boot checks failed";}
    else if(!check_target(&unused)){slot_status=6;status="OFF / target check failed";}
    else{slot_status=7+info.partition;status=info.partition==0?"READY / target B":"READY / target A";}
    din_slots(info.partition,status);
}
