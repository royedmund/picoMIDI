# FBTEST.COM for Atari XE / XEGS and picoMIDI

Use the COM file on BW-DOS. It is an Atari executable. No firmware or disk image replacement is needed for picoMIDI v0.9.16.

1. With power off check the Pico board's OUT 1 selector is TX 04 (GP4). Connect only OUT 1 to Yamaha FB-01 MIDI IN with a MIDI cable. Leave the controller and MIDI return disconnected. Use the FB-01 headphone jack or audio outputs, starting with the level low.
2. Boot the Atari and Pico, then power up the Yamaha. Save any temporary edits you need before changing voices. On the Yamaha use SYSTEM SET UP to reach Configuration Memory and select 17 (single). Use VOICE SELECT to reach Voice Bank and select bank 3 for the first ROM set. Return to the voice name display.
3. Copy FBTEST.COM to D2:>MUSIC with the usual file manager. Close the transfer session and other MIDI players. At the BW-DOS prompt type FBTEST or D2:>MUSIC>FBTEST.COM. Launch directly to avoid the older DESK launcher issue.
4. Listen for middle C on MIDI channel 1. After that each of the 48 voices plays C, E and G in succession. The cycle repeats. Voice numbers on the Atari show what it requests. There is no return cable or acknowledgement from the Yamaha.

SPACE repeats the current test until pressed again. S starts an endless scan of channels 1 through 16, one middle C per channel without program changes. Press SPACE during a sounding channel to begin cycling voices there. ESC stops playback and returns to DOS.

If the Yamaha voice name changes but you hear nothing, check audio level, headphones, voice allocation and key range. If the scan is silent and names never change, check the jumper, OUT versus IN, cable and Yamaha receive settings. A MIDI/error message during this isolated test is worth recording along with the channel and voice number. An Atari upload or status error means the Pico session itself needs checking.

The program uses the shared SDK MUS1 service, a single 128-byte clip page and 16-byte status replies. It sends Note On, Note Off and Program Change 0 through 47. No reset, bank command, SysEx or memory store is sent. The last selected voice remains active. ESC releases the clip service. The Atari uses the standard console and leaves VGA untouched.

## Build from the package root with cc65

    ca65 -I sdk demo/fbtest/fbtest.s -o fb.o
    ld65 -t none fb.o -o FBTEST.COM

## Optional Linux test

Set XE to an Atari-XE-XEGS-BW-DOS checkout at 3823e6216a59716bbddf589b93293d6daec8c1fd and install py65 1.2.0.

    cc -std=c11 -Wall -Werror -I"$XE/PICO/firmware" -Isdk -fPIC -shared demo/fbtest/check.c -o clip.so
    python3 demo/fbtest/test.py FBTEST.COM ./clip.so

The test emulates the 6502 and OS calls and exercises the firmware scheduler and DIN byte serializer. It cannot check the physical UART, wiring or sound.

Yamaha manual https://www.opl3.com/wp-content/uploads/2018/11/FB01E.pdf
Board settings https://github.com/royedmund/picoMIDI
