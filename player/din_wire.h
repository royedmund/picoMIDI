#pragma once
#include <stdint.h>
#include <stdbool.h>
// The Atari SIO ABI carries four-byte records. Only MIDI bytes go on DIN.
bool din_send(uint8_t kind,uint8_t a,uint8_t b,uint8_t c,bool verbose);
int din_receive(uint8_t data[64],uint16_t *actual);
