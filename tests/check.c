#include <assert.h>
#include <stdint.h>
static unsigned now,n;
static uint8_t wire[1024];
static void din_byte(uint8_t b){assert(n<sizeof wire);wire[n++]=b;}
static uint32_t now_ms(void){return now;}
#include <string.h>
static int read_cfg(const char *path,char *buf,unsigned capacity){
    if(strcmp(path,"0:/PROFILES/7D/01020304.CFG"))return 0;
    const char cfg[]="Test Keys\ncontroller\nNo sounds\nKeys\nTest action\n0000\n0\nF0 7D id F7\n";
    assert(sizeof cfg<capacity);strcpy(buf,cfg);return 1;
}
#include "../player/engine.c"
#define RX(...) do {U x[]={__VA_ARGS__};for(unsigned j=0;j<sizeof x;j++)receive(x[j]);}while(0)
int main(void){
    key('S');
    assert(n==6&&!memcmp(wire,(U[]){240,126,127,6,1,247},6));
    RX(240,126,16,6,2,65,65,2,0,0,0,3,0,0,247);
    assert(found[2]&&route(0)==2);
    RX(240,126,22,6,2,0,1,2,3,4,5,6,0,0,0,0,247);
    draw(); assert(strstr(screen[2],"00 01 02 03 04 05 06"));
    key('K');now=800;tick();assert(n==14&&wire[7]==67);
    RX(240,67,117,0,0,4,0,0,1,5,124,247);
    assert(!found[1]);
    RX(240,67,117,0,0,4,0,0,1,5,123,247);
    assert(found[1]);now+=800;tick();assert(!scanning);
    key('S');assert(route(0)<0);now+=800;tick();now+=800;tick();
    assert(strstr(notice,"NO REPLY"));
    for(int i=0;i<N;i++){selected=i;key('M');}
    assert(route(0)==0&&route(1)==1&&route(9)==3&&route(15)==4);
    key('L');n=0;
    RX(192,48,153,38,248,99,38,0,153,1,99);
    assert(n==8&&!memcmp(wire,(U[]){192,6,153,40,99,153,40,0},8));
    key('X');n=0;key('Y');assert(n==22&&wire[9]==29&&wire[20]==30);
    key('A');n=0;key('Y');assert(n==22&&wire[9]==45&&wire[20]==37);
    key('V');draw();key('V');draw();assert(strstr(screen[12],"SC-55"));
    key('S'); RX(240,126,23,6,2,125,1,2,3,4,0,0,0,0,247);
    assert(extras==1&&found[BUILT]&&profile_at(BUILT)->mask==0);
    selected=BUILT;action=0;n=0;key('Y');assert(n==4&&wire[2]==23);
    puts("PASS: identity, timeout, checksum, routes, notes, programs, SysEx and UI");
}
