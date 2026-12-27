# WaveBars · bare Pico 2 W and Waveshare VGA PS2 Board

Independent Pico SDK project. No Atari, MIDI, SD, Wi-Fi, serial console or other firmware required. USB supplies power. The display stays static.

## Wire with power disconnected

Use the printed GPIO numbers and the Waveshare **20-pin header** labels. This uses one resistor-ladder input per colour. Do not use the plain R/G/B header pins here.

| Pico GPIO | Physical pin | Waveshare label | Header pin | VGA socket |
|---|---:|---|---:|---:|
| GP10 | 14 | VGA_R2 | 15 | 1 |
| GP11 | 15 | VGA_G2 | 11 | 2 |
| GP12 | 16 | VGA_B2 | 16 | 3 |
| GND | 18 | GND | 3 or 4 | 10 and RGB returns |
| GP14 | 19 | VGAVS | 8 | 14 |
| GP15 | 20 | VGAHS | 7 | 13 |

Leave GP13, VCC, PS/2 and all other header pins open. Keep leads short. No extra RGB resistors are needed on R2/G2/B2. Existing 100 ohm series resistors on sync can stay. Never feed 3.3 V GPIO straight into the plain R/G/B connections. Those are the analogue output nodes.

The supplied Waveshare schematic dated 2013-11-26 shows two 1 kΩ resistors in parallel per selected bit. This gives 500 Ω series resistance. At 3.3 V with a 75 Ω monitor input the ideal high is 0.43 V, or 0.23 V if the drawn 75 Ω onboard shunt is also populated. The actual board population is unconfirmed. Expect reduced brightness. The aim is visible bars and stable sync.

## Run

Select VGA on the monitor. Connect the VGA cable. Hold BOOTSEL while connecting the Pico to USB, release, and copy WAVEBARS.uf2 to RP2350. This replaces the current program. To restore it, repeat with the previous UF2.

Expect white strips along the top and bottom and eight equal vertical bars from left to right, white, yellow, cyan, green, magenta, red, blue and black. The strips mark the right edge of the black bar. There is no LED or COM port output.

## Implementation and verification

One PIO state machine emits constant spans from SRAM. Each word holds six pin values and a 26-bit duration counter. GP13 is never assigned to PIO. At 126 MHz each pixel occupies five cycles. Horizontal active/front/sync/back is 640/16/96/48 pixels. Vertical is 480/10/2/33 lines. Both pulses are active low. This gives 25.2 MHz, 31.5 kHz and 60 Hz. The CPU feeds the joined FIFO continuously with interrupts disabled. This is a dedicated generator.

With the Pico SDK 2.3.0, Arm toolchain, CMake and Ninja available and PICO_SDK_PATH set, run these commands from this directory.

```sh
cc -std=c11 test.c -o test-bars && ./test-bars
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
```

The host test checks the generated frame against independent pixel and sync boundaries. It cannot check physical signals, FIFO behaviour or monitor lock.

References: [Waveshare](https://www.waveshare.com/wiki/VGA_PS2_Board), [Pico 2 W pinout](https://datasheets.raspberrypi.com/picow/pico-2-w-pinout.pdf), [V. Hunter Adams on VGA timing](https://vanhunteradams.com/Pico/VGA/VGA.html).
