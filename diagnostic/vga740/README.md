# Standalone VGA8 comparison for Pico 2 W

[VGA740.uf2](../../firmware/diagnostic/VGA740.uf2) calls the original [BW-DOS 0.7.40](https://github.com/royedmund/Atari-XE-XEGS-BW-DOS/tree/962f00c379482212705e84190de32d2fa8bd76a5/PICO/experimental/VGA) driver in mode 30. The build applies that revision's own VGA patch and compiles its driver unchanged. This isolates the display from SD, Atari SIO, MIDI and Wi-Fi.

1. Power down. Use the [project VGA pinout](../../docs/VGA.md).
2. Select VGA on the monitor. Hold BOOTSEL while plugging in USB, release it and copy VGA740.uf2 to the boot drive. This replaces the installed firmware. Reflash your normal picoMIDI UF2 to restore it.
3. Expect the static screen below. The original SELECT legend is inactive. No LED heartbeat is required.

![Host rendering of the original mode 30 framebuffer](../../firmware/diagnostic/VGA740.png)

If the screen stays blank, check the USB serial port at 115200. The message repeats every second. A start failure points to driver initialisation. A started message confirms the function returned success. Check sync at the adaptor and then at the VGA connector in that case. A successful picture confirms this driver works on the current setup.

To rebuild with the Pico SDK configured, run `bash diagnostic/vga740/build.sh` from the repository root. Output is `build-vga740/VGA740.uf2`.
