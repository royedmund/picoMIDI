#include <stdbool.h>
#include <stdint.h>
#include <string.h>
#include <assert.h>
#include "../player/din.h"
#define ATARI_FW_MAJOR 0
#define ATARI_FW_MINOR 9
#define ATARI_FW_PATCH 7

static bool active;
static char lines[30][81];
static void line(int row,int colour,const char *s,bool reverse){
    assert(!reverse && colour && strlen(s)<=80);
    strcpy(lines[row],s);
}
static void banner_coloured(int row,const char *left,const char *right,int fg,int bg){
    assert(fg && bg>=0 && strlen(left)+strlen(right)<=37);
    strcpy(lines[row],right);
}
static uint8_t grid[30][80];
static void cell(int r,int c,int code,int attr){assert((attr||code==128)&&r>=0&&r<30&&c>=0&&c<80);grid[r][c]=code;}
static uint32_t pixels[480][80],previous[2400];
static unsigned rgb111(unsigned x){return x;}
static unsigned rgb_pin(unsigned x){return x;}
static unsigned glyph(unsigned c,unsigned y){return (c+y)&255;}
static unsigned encode8(unsigned x,unsigned mask,unsigned fg,unsigned bg){
    (void)x;
    unsigned word=0;
    for(unsigned k=0;k<8;k++)word|=((mask>>k)&1?fg:bg)<<(3*k);
    return word;
}
static void vga_stop(void){active=false;}
static bool vga_start(int mode){din_release();assert(mode==31);if(active)return false;active=true;memset(grid,0,sizeof grid);return true;}
#include "../player/display.inc"
int main(){
 din_boot();
 assert(active && !strcmp(lines[6],"v0.9.7") && strstr(lines[9],"29 DEC 2026"));
 assert(gm_begin()&&din_owner==DIN_GM);
 gm_line(8,7,"GM");gm_file_line(8,3,"FILES");
 gm_present(false);assert(pixels[128][0]==encode8(0,'G'-32,7,0));
 gm_present(true);assert(pixels[128][0]==encode8(0,'F'-32,3,0));
 din_release();din_boot();
 assert(!din_storage(false,false,false));assert(strstr(lines[20],"Mount failed"));
 assert(din_storage(true,true,false));assert(strstr(lines[20],"recovery"));
 assert(din_storage(true,false,false));assert(strstr(lines[20],"SD mounted"));
 din_slots(0,"READY / target B");assert(strstr(lines[21],"Active A") && grid[23][20]=='R'-32);
 din_slots(1,"READY / target A");assert(strstr(lines[21],"Active B"));
 din_slots(-1,"OFF / outside A or B");assert(strstr(lines[21],"No confirmed") && grid[23][20]=='O'-32);
 for(int n=0;n<4096;n++)din_boot_frame(0x31,0x52);
 assert(din_owner==DIN_BOOT && grid[18][24]=='1'-32 && grid[18][61]=='3'-32 && grid[18][67]=='2'-32);
 din_boot_frame(0x6d,0x78);
 assert(din_owner==DIN_BOOT && active && grid[18][67]=='8'-32);
 din_release();din_boot();
 assert(din_storage(false,false,true));
 din_boot_frame(0x6d,0x71);
 assert(active && strstr(lines[20],"absent") && strstr(lines[24],"VGA READY"));
 assert(!strcmp(lines[6],"v0.9.7"));
 assert(din_owner==DIN_BOOT); // standalone, no Atari attached
 assert(vga_start(31) && din_owner==DIN_FREE);
 din_boot_frame(0x31,0x52);assert(grid[18][61]==0);
 din_boot();assert(din_owner==DIN_FREE && active); // native app owns VGA
 assert(!din_storage(false,false,true));
}
