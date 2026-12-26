# VGAONLY 1.0 · Pico 2 W bench test

[Download VGAONLY.uf2](https://github.com/royedmund/picoMIDI/raw/refs/heads/main/firmware/diagnostic/VGAONLY.uf2).
This is a temporary standalone program. Copy it to RP2350 in BOOTSEL mode.
It replaces the installed program. Do not use the Wi-Fi updater. Leave
the SD module, Atari SIO, MIDI cables and 12 V supply disconnected. Use USB
power and the existing VGA adapter. No BW-DOS, storage or MIDI code runs.
The wireless chip is used only for the onboard LED. No network is joined.

With power disconnected, check these six connections. Numbers on the right
refer to the 20-pin adapter header. With USB at the top, the first row of
this table starts at the bottom of J5 and each subsequent row moves up.

| J5 | Pico physical pin | Series resistor | VGA module |
|---|---:|---|---|
| GP15 | 20 | 100 ohm | VGAHS 7 |
| GP14 | 19 | 100 ohm | VGAVS 8 |
| GND | 18 | direct | GND 3 |
| GP13 | 17 | unused | leave open |
| GP12 | 16 | 330 ohm | B 10 |
| GP11 | 15 | 330 ohm | G 9 |
| GP10 | 14 | 330 ohm | R 12 |

Leave VCC, PS/2 and the numbered colour inputs open. Confirm the monitor
is set to VGA and the cable works with another source.

## Read the result

The pattern stays on indefinitely. Look for a white outline, vertical bars
(white, yellow, cyan, green, magenta, red, blue, black) and three horizontal
strips (red, green, blue). The single PIO state machine outputs eight pixels
per sample, 100 samples per line, 525 lines per frame, negative sync.
It bypasses the normal firmware's two synchronised state machines.

* Slow blink, about one per second — both sync pulse counts are in range at
  the Pico. If the monitor reports no signal, check ground and both sync
  connections first. Counts alone cannot verify the cable or signal levels.
* Three short flashes per group — at least one local sync count is off.
  Disconnect power and check for a short. Retest with the VGA adapter
  disconnected to isolate its effect.
* No blink — check USB enumeration, the file flashed and LED initialisation.
  VGA starts first. An LED failure alone cannot establish that the Pico failed.
* If the monitor reports 640 x 480 but the picture is black, inspect RGB,
  the series resistors and common ground. If the pattern is correct, the
  next comparison is the full firmware on unchanged wiring.

The optional USB CDC serial port prints VGAONLY and measured HSYNC and VSYNC
once a second. Use 115200 baud in a serial terminal. Expect roughly
31500 Hz and 60 Hz. No separate UART adapter is needed.

Reinstall [0.8.2](https://github.com/royedmund/picoMIDI/raw/refs/heads/main/firmware/0.8.2/atari_sio_updater.uf2)
via BOOTSEL when finished. No SD card changes are needed.

## Build separately

With Pico SDK 2.3.0 and its submodules installed, run from the repository root.

```sh
cmake -S diagnostic -B build-vga -DPICO_BOARD=pico2_w
cmake --build build-vga --target VGAONLY
```
