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
void din_release(void);
void din_boot(void);
bool din_media_unavailable(void);
bool din_storage(bool mounted,bool fault,bool unavailable);
void din_boot_frame(uint8_t device,uint8_t command);
void din_check_slots(void);
void din_slots(int slot,const char *status);
void gm_control(int c,int busy);
void gm_row(unsigned row,uint8_t *out);
void gm_line(unsigned row,unsigned colour,const char *s);
bool gm_begin(void);
void gm_file_line(unsigned row,unsigned colour,const char *s);
void gm_present(bool files);
void gm_vu(uint8_t *out);
void gm_config(unsigned key,uint8_t *out);
