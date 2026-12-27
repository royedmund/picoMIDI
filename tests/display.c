#include <stdbool.h>
#include <stdint.h>
#include <string.h>
#include <assert.h>
#include "../player/din.h"
#define ATARI_FW_MAJOR 0
#define ATARI_FW_MINOR 8
#define ATARI_FW_PATCH 3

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
static void vga_stop(void){active=false;}
static void blank_frame(void){memset(grid,0,sizeof grid);memset(lines,0,sizeof lines);}
static bool vga_start(int mode){din_release();assert(mode==31);if(active)return false;active=true;memset(grid,0,sizeof grid);return true;}
#include "../player/display.inc"
int main(){
 uint8_t line[40];
 din_boot();
 assert(active && !strcmp(lines[6],"v0.8.3") && strstr(lines[9],"27 DEC 2026"));
 assert(!din_storage(false,false,false));assert(strstr(lines[20],"Mount failed"));
 assert(din_storage(true,true,false));assert(strstr(lines[20],"recovery"));
 assert(din_storage(true,false,false));assert(strstr(lines[20],"SD mounted"));
 for(int n=0;n<4096;n++)din_boot_frame(0x31,0x52);
 assert(din_owner==DIN_BOOT && grid[18][24]=='1'-32 && grid[18][61]=='3'-32 && grid[18][67]=='2'-32);
 memset(line,33,40);
 din_show(24,line,true);assert(din_owner==DIN_BOOT);
 din_show(23,line,true);
 assert(din_owner==DIN_TEXT && active && grid[26][59]==33 && !lines[6][0]);
 din_show(2,line,true);
 memset(line,'G',40);din_show(0,line,false);
 assert(grid[3][20]==39&&grid[4][20]==0);
 din_release();active=true;
 memset(line,0,40);din_show(0,line,true);
 assert(grid[3][20]==39);
 active=false;din_show(1,line,true);
 assert(grid[3][20]==0&&grid[4][20]==0&&grid[5][20]==33);
 din_release();din_boot();
 assert(din_storage(false,false,true));
 din_boot_frame(0x6d,0x71);
 assert(active && strstr(lines[20],"absent") && strstr(lines[24],"VGA READY"));
 assert(!strcmp(lines[6],"v0.8.3"));
 assert(din_owner==DIN_BOOT); // standalone, no Atari attached
 din_show(0,line,false);
 assert(din_owner==DIN_PLAYER && active && !lines[6][0]);
 din_boot_frame(0x31,0x52);assert(grid[18][61]==0);
 din_release();din_boot();
 assert(vga_start(31) && din_owner==DIN_FREE);
 din_boot();assert(din_owner==DIN_FREE && active); // native app owns VGA
 assert(!din_storage(false,false,true));
}
