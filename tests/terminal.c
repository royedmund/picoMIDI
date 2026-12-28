#include <assert.h>
#include <string.h>
#include "console.c"
static unsigned len;
static uint8_t reply_bytes[100];
void telnet_out(const uint8_t *b,unsigned n){
    assert(n<=sizeof reply_bytes); memcpy(reply_bytes,b,n);len=n;
}
int main(void){
    console_size80(true);
    for(const char *p="\2333;4HX";*p;p++)console_raw(*p);
    assert(screen[2*80+3]=='X'-32);
    for(const char *p="\033[?6n";*p;p++)console_raw(*p);
    assert(len==7 && !memcmp(reply_bytes,"\033[?3;5R",7));
    console_raw(0x85);assert(x==0&&y==3);
    console_raw(0x8d);assert(y==2);
    console_raw(0x90);console_raw('!');console_raw(0x9c);assert(x==0);
    uint8_t t[]={255,250,24,1,255,240};
    for(unsigned i=0;i<sizeof t;i++)console_feed(t[i]);
    assert(len==11&&!memcmp(reply_bytes+4,"VT220",5));
    console_size80(false);console_raw(0x9b);assert(esc==TEXT);
    console_ansi(true);console_raw(0x9b);assert(x==1);
    console_start(false);assert(cols==40 && !vt200());
}
