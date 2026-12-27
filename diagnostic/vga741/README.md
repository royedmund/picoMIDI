# Pico 2 W standalone VGA741

[Download VGA741.uf2](../../firmware/diagnostic/VGA741.uf2). The [BW-DOS project](https://github.com/royedmund/Atari-XE-XEGS-BW-DOS/tree/2115fd4ba3c230d6d2381b0e630a39b293598f9c/PICO/experimental/VGA) records a hardware pass for the 0.7.41 colour bars. VGA740 predates that fix. This standalone build uses the 0.7.41 driver and mode 30 unchanged, with a new USB console and a two-second startup delay. The complete original Atari environment is absent.

Leave the [six VGA connections](../../docs/VGA.md) in place. Power the monitor and select VGA first. Use BOOTSEL to copy the UF2. It replaces the installed firmware until you reflash your normal UF2. No SD card, MIDI, SIO or wireless connection is needed. The old SELECT legend is inactive.

The USB console (115200) reports falling edges counted at GP15 and GP14 over one second, plus the last vertical interval. Expect about 31.5 kHz, 60 frames per second and 16680 microseconds. LOCAL SYNC OK is a coarse check at the Pico pads. It cannot detect monitor lock, signal amplitude or a break after the pads. If the screen stays blank, keep one line of output. If sync is good, try an independent working VGA source on the same cable and screen to isolate the receiving end. No rewiring is needed for this comparison.

With PICO_SDK_PATH set, run `bash diagnostic/vga741/build.sh` from the project root. It tests the colour bars and all 525 sync words before building build-vga741/VGA741.uf2.
