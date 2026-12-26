#include <stdbool.h>
#include <stdint.h>
#include <string.h>
#include <assert.h>
static bool active;
static uint8_t grid[30][80];
static void cell(int r,int c,int code,int attr){assert(attr&&r>=0&&r<30&&c>=0&&c<80);grid[r][c]=code;}
static void vga_stop(void){active=false;}
static bool vga_start(int mode){assert(mode==31);if(active)return false;active=true;memset(grid,0,sizeof grid);return true;}
#include "../player/display.inc"
int main(){
 uint8_t line[40];
 memset(line,33,40);
 for(unsigned row=0;row<24;row++)din_show(row,line,true);
 assert(grid[26][59]==33);
 memset(line,'G',40);din_show(0,line,false);
 assert(grid[3][20]==39&&grid[4][20]==0);
 din_release();active=true;
 memset(line,0,40);din_show(0,line,true);
 assert(grid[3][20]==39);
 active=false;din_show(1,line,true);
 assert(grid[3][20]==0&&grid[4][20]==0&&grid[5][20]==33);
}
