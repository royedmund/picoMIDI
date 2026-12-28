#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../player/din_wire.h"
typedef uint8_t U;
static U wire[128];
static unsigned pos,n;
enum {uart1=1};
static void send(U *msg,unsigned bytes){assert(n+bytes<=sizeof wire);memcpy(wire+n,msg,bytes);n+=bytes;}
static bool uart_is_readable(int p){assert(p==1);return pos<n;}
static U uart_getc(int p){assert(uart_is_readable(p));return wire[pos++];}
#include "../player/serial.inc"
int main(void){
    U out[64];uint16_t size;
    assert(din_send(12,192,30,0,false));
    assert(din_send(9,144,60,90,false));
    assert(n==5&&!memcmp(wire,(U[]){192,30,144,60,90},5));
    assert(!din_send(16,0,0,0,false));
    send((U[]){61,248,0,240,65,16,66,247,242,1,2},11);
    assert(din_receive(out,&size)&&size==28);
    assert(!memcmp(out,(U[]){12,192,30,0,9,144,60,90,15,248,0,0,9,144,61,0,
                            4,240,65,16,6,66,247,0,3,242,1,2},28));
    assert(!din_receive(out,&size)&&!size);
    send((U[]){240,65},2);
    assert(!din_receive(out,&size));
    send((U[]){247},1);
    assert(din_receive(out,&size)&&size==4&&out[0]==7&&out[3]==247);
    puts("PASS: serial bytes, running status, real-time, system common and split SysEx");
}
