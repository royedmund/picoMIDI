#pragma once
#include <stdint.h>
#include <stdbool.h>
void din_init(void);
void din_poll(void);
void din_control(int c,int busy);
bool din_playing(void);
bool din_event(uint8_t s,uint8_t a,uint8_t b);
bool din_passthrough(void);
void din_legacy(void);
void din_row(unsigned row,uint8_t *out);
void din_show(unsigned row,const uint8_t *data,bool mirror);
void din_release(void);
void din_boot(void);
void din_storage(bool mounted,bool fault);
void din_boot_poll(void);
