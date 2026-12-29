#include <assert.h>
static Studio ram;
static uint32_t video[600*80];
static uint64_t clock_us;
static uint8_t input[4],output[4096];
static int sent;
Studio *studio_claim(void){return &ram;}
uint32_t *studio_switch(bool wide){(void)wide;return video;}
uint32_t *studio_frame(void){return video;}
#ifdef CAPTURE
#include "font_vt100.h"
unsigned studio_font(unsigned c,unsigned y){return font_vt100[c][y];}
#else
unsigned studio_font(unsigned c,unsigned y){return (c+y)&255;}
#endif
#define gm_begin() 1
#define din_release() ((void)0)
#define time_us_64() clock_us
#define uart_is_writable(x) 1
#define uart_is_readable(x) input[0]
#define uart_putc_raw(x,v) output[sent++]=(v)
#define uart_tx_wait_blocking(x) ((void)0)
#define din_receive(b,n) do{memcpy(b,input,4);input[0]=0;*n=4;}while(0)
#define tuh_init(x) 1
#define HID_PROTOCOL_REPORT 1
#define tuh_hid_set_protocol(d,i,p) 0
#define tuh_deinit(x) ((void)0)
#define tuh_task_ext(a,b) ((void)0)
#define HID_ITF_PROTOCOL_MOUSE 2
#define tuh_hid_interface_protocol(d,i) 2
#define tuh_hid_receive_report(d,i) ((void)(d),(void)(i))
