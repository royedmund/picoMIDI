# DINCHECK for Atari BW-DOS and picoMIDI 0.9.16

1. Copy DINCHECK.COM to D2:>MUSIC. End file transfers and players. Start from a fresh boot if another application has been using MIDI.
2. With the power off verify the carrier links OUT 1 TX 04 and IN RX 05. Use the DIN cable that worked from Axiom to Yamaha to connect Pico OUT 1 directly to Pico IN. Leave OUT 2 unused.
3. Run DINCHECK directly at the BW-DOS prompt. No sound is expected in a cable loop. The four received note messages should be 90 3C 58, 80 3C 00, 90 43 60 and 80 43 00 in hex.
4. PASS means the two notes and releases returned through the loop. For a sound test, connect Pico OUT 1 directly to the Yamaha MIDI IN on channel 1 and rerun. Expect C and G and NO RETURN with the input disconnected. If silent, try the same lead into the Roland SC-55 on channel 1.
5. If the loop shows NO RETURN or PARTIAL, leave DINCHECK listening. Move only the OUT 1 end to Axiom MIDI OUT. Play a key. RX rows show incoming notes. If these work, concentrate on the Pico output side. A failed loop alone cannot isolate the faulty component. A Pico or SIO error indicates a service problem. ESC releases the monitor.

The monitor never echoes. It reads parsed Note On and Off messages, not electrical levels or raw framing errors. The test drains old events, releases RXM, schedules four MUS1 events, closes playback and reads the buffered UART data via RXM. Other clients draining the FIFO can interfere. No SysEx or program changes.

Build with cc65 at the package root

    ca65 -I sdk demo/dincheck/dincheck.s -o dc.o
    ld65 -t none dc.o -o DINCHECK.COM

Host tests use py65 1.2.0 with XE set to Atari-XE-XEGS-BW-DOS commit 3823e6216a59716bbddf589b93293d6daec8c1fd

    cc -std=c11 -Wall -Werror -I"$XE/PICO/firmware" -Isdk -fPIC -shared demo/dincheck/check.c -o dc.so
    python3 demo/dincheck/test.py DINCHECK.COM ./dc.so

These tests simulate Atari OS calls and the cable using the firmware clip scheduler, DIN serializer, parser and receive queue. They cannot measure the hardware.
