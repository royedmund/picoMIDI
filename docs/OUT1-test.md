# Standalone DIN OUT 1 test

For normal use, press T in VGAGM to test notes without replacing firmware. The standalone midi_out_test.uf2 replaces the player and disk service. It now uses the same GP4 jumper as the player. Avoid earlier test binaries that drive GP0, the SIO transmit pin.

With power disconnected, check OUT 1 on GP4, IN on GP5 and OUT 2 on GP8. Disconnect the Atari for the standalone test. Connect OUT 1 to your synth's MIDI IN and set a low listening volume. Expect middle C on channel 1 once a second. Reinstall the player UF2 after testing.

Build from the project root with the Pico SDK configured.

```sh
cmake -S . -B build -DPICO_BOARD=pico2_w
cmake --build build --target midi_out_test
```
