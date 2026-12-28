# Simple VGA interface · Pico 2 W and Waveshare VGA PS2 Board

[Complete build guide](Build-guide.md) · [Wiring sheet 2](Bench-wiring.pdf#page=2)
Use this six-wire RGB111 pinout for picoMIDI. The pin numbers in the last column are on the Waveshare **20-pin header**, separate from the monitor socket. Match the printed labels with power disconnected.

| Signal | Pico GPIO | Pico physical pin | Waveshare label | Header pin |
|---|---|---:|---|---:|
| Red | GP10 | 14 | VGA_R2 | 15 |
| Green | GP11 | 15 | VGA_G2 | 11 |
| Blue | GP12 | 16 | VGA_B2 | 16 |
| Ground | GND | 18 | GND | 3 or 4 |
| Vertical sync | GP14 | 19 | VGAVS | 8 |
| Horizontal sync | GP15 | 20 | VGAHS | 7 |

Use the board's built-in resistor network. Leave the plain R, G and B pins (12, 9 and 10), unused colour bits, VCC and PS/2 disconnected. No additional RGB resistors are needed on these three numbered inputs. Existing 100 Ω sync resistors can stay. GP13 is unused.

Reserve GP12 for blue. Keep both MIDI OUT selectors off GP12 when using the carrier. Follow the [DIN jumper map](../README.md#before-connecting-the-atari).

## Reference test · 27 December 2026

[WaveBars source](https://github.com/royedmund/picoMIDI/tree/29fad4ae382014f3a80c01f14658a9eb94028726/waveshare) · [WAVEBARS.uf2](https://github.com/royedmund/picoMIDI/raw/29fad4ae382014f3a80c01f14658a9eb94028726/waveshare/WAVEBARS.uf2)

The standalone test on a bare Pico 2 W and HP monitor showed all eight bars in order, white, yellow, cyan, green, magenta, red, blue and black, with white strips above and below. WaveBars targets 640 × 480 at 60 Hz. This confirms the standalone pattern. Testing on the Midimuso carrier with the full DIN firmware remains separate.

WaveBars replaces the installed firmware when flashed via BOOTSEL. A working display needs no further flashing to adopt this pinout.
