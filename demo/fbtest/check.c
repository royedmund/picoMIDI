// Portable host adapter for the actual MCU clip scheduler and DIN serializer.
#include <assert.h>
#include "music_clip.h"
typedef uint8_t U;
U wire[256];int count;
static void send(U *p,int n){assert(count+n<=256);memcpy(wire+count,p,n);count+=n;}
#define uart_is_readable(port) 0
#define uart_getc(port) 0
#include "din_serial.inc"
static music_clip m;
static unsigned now;
void reset(void){mc_reset(&m);count=0;}
int load(U *data){count=0;return mc_load(&m,0,data);}
int play(int gen){return mc_arm(&m,gen);}
void tick(int ms){now+=ms;mc_tick(&m,now,din_send);}
void stop(void){if(mc_busy(&m)){atomic_store(&m.cancel,true);tick(1);}}
int state(void){return atomic_load(&m.state);}
