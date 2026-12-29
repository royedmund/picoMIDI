#pragma once
#include <stdint.h>
#include <stdbool.h>
bool studio_active(void);
void studio_poll(void);
bool studio_worker(void);
bool studio_request(unsigned id,unsigned key,uint8_t *data);
void pad_idle(void);
void pad_reply(unsigned id,uint8_t *p);
void pad_close(void);
