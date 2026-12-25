// Midimuso picoMIDI, factory jumpers. Only OUT 1 is driven.
#include "pico/stdlib.h"
#include "hardware/uart.h"

#define MIDI_UART uart0
#define OUT1_TX 0
#define MIDDLE_C 60

// Send one complete MIDI channel message, including its status byte.
static void send_note(uint8_t status, uint8_t velocity) {
    const uint8_t message[] = {status, MIDDLE_C, velocity};
    uart_write_blocking(MIDI_UART, message, sizeof message);
}

int main(void) {
    // DIN MIDI uses 31.25 kbaud with 8 data bits, no parity and 1 stop bit.
    uart_init(MIDI_UART, 31250);
    uart_set_format(MIDI_UART, 8, 1, UART_PARITY_NONE);
    gpio_set_function(OUT1_TX, GPIO_FUNC_UART);

    // Channel 1 has a zero low nibble. Leave the synth's patch untouched.
    while (true) {
        send_note(0x90, 80); // Note On
        sleep_ms(500);
        send_note(0x80, 0);  // Note Off
        sleep_ms(500);
    }
}
