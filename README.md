# picoMIDI • MIDI OUT 1 test

Pico 2 W and Midimuso picoMIDI with the factory jumpers. This standalone test
plays middle C once per second on **OUT 1**. No computer software, Wi-Fi,
MIDI input or SD card is needed during playback.

1. Connect **MIDI OUT 1** to a synth's **MIDI IN** with a 5-pin MIDI cable.
   On a Roland SC-55, use MIDI IN A and make sure a melodic part receives
   channel 1. Start with the volume low and connect headphones or speakers.
2. Download the UF2 from the repository's firmware folder or extract it from
   the [latest successful Actions build](../../actions/workflows/build.yml).
3. With the Pico unpowered, hold BOOTSEL while plugging in a USB data cable.
   Release BOOTSEL and copy **midi_out_test.uf2** to the RP2350 drive.
   This replaces the installed program. The drive disappears on reboot.
4. Listen for a half-second tone followed by half a second of silence.
   The receiving synth chooses the sound. Disconnect power during a gap to stop.

| Socket | Default pin | Test behaviour |
| --- | --- | --- |
| IN | GP1 / UART0 RX | Unused |
| OUT 1 | GP0 / UART0 TX | 31,250 baud, 8N1 |
| OUT 2 | GP4 / UART1 TX | Unused |

A MIDI monitor should show `90 3C 50` and then `80 3C 00` about 500 ms later.
If silent, check the OUT 1 jumper is on GP0, the cable direction and the
receiver's channel, mute and audio settings. If interrupted mid-note, use
the receiver's panic function to silence a sustained note.

## Building locally

With CMake, the Arm embedded GCC toolchain and Pico SDK 2.1.1 installed,
set PICO_SDK_PATH to the SDK checkout and run from the project directory.

```sh
cmake -S . -B build -DPICO_BOARD=pico2_w
cmake --build build --target midi_out_test
```

The result is `build/midi_out_test.uf2`. The SDK may download picotool
on the first build.
