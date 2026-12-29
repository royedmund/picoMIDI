#pragma once
#include <stdint.h>
#include <stdbool.h>
// Include after the Pico UART API or the test adapter. Firmware grants
// exclusive ownership to the player or Studio before these operations.
static inline bool midiAvailable(void){return uart_is_readable(uart1);}
static inline void midiWriteByte(uint8_t value){uart_putc_raw(uart1,value);}
static inline void midiDrain(const uint8_t queue[512],int head,int *tail){
    while(*tail!=head && uart_is_writable(uart1)){
        midiWriteByte(queue[*tail]);
        *tail=(*tail+1)&511;
    }
}
static inline void midiWait(void){uart_tx_wait_blocking(uart1);}
