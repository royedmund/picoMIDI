#include <assert.h>
#include <string.h>
#include <stdbool.h>
#include <stdint.h>
typedef struct {int partition;} boot_info_t;
static int id,link=1,active;
static bool boot_ok=true,valid=true;
static const char *label;
static bool rom_get_boot_info(boot_info_t *b){b->partition=id;return id!=-2;}
static int rom_get_b_partition(int p){assert(p==0);return link;}
static bool check_target(uint32_t *out){*out=1;return valid;}
void din_slots(int slot,const char *s){active=slot;label=s;}
#define ATARI_UPDATE_FLASH 1
#include "../player/slots.inc"
int main(void){
 id=-2;din_check_slots();assert(active==-1 && strstr(label,"unavailable"));
 id=-1;din_check_slots();assert(slot_status==2 && active==-1 && strstr(label,"outside"));
 id=0;din_check_slots();assert(active==0 && strstr(label,"target B"));
 id=1;din_check_slots();assert(active==1 && strstr(label,"target A"));
 link=0;din_check_slots();assert(strstr(label,"pair missing"));
 link=1;boot_ok=false;din_check_slots();assert(strstr(label,"boot checks failed"));
 boot_ok=true;valid=false;din_check_slots();assert(strstr(label,"target check failed"));
}
