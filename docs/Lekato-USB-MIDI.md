# Lekato USB MIDI on Pico 2 W

Development branch `usb-midi` starts at [the MidiMuso bench snapshot](https://github.com/royedmund/picoMIDI/commit/20cde3089878bccd0f5652f095b63469a032c3b2). The inherited firmware still uses DIN MIDI. No USB MIDI build has been validated on this branch.

## Hardware change

Use the Lekato USB MIDI adapter with the Pico acting as USB host. Retire the MidiMuso UART1 assignments on GP4 (TX, both outputs) and GP5 (RX). Both pins are available on the new hardware. The inherited firmware may still drive them until UART MIDI initialisation is removed. Leave Atari SIO unchanged.

Use [Atari-XE-XEGS-BW-DOS](https://github.com/royedmund/Atari-XE-XEGS-BW-DOS) as the USB MIDI reference. Integrate with the existing USB mouse host and shared MIDI services. Check USB device removal, reconnection and Wi-Fi interaction before release.

## Bench handover, 31 December 2026

Both MidiMuso outputs passed direct cable loopback. Both gave silence and NO RETURN when connected directly to the FB-01 on channel 1 with MIDI THRU returning to the Pico. Inserting the SC-55 between OUT 1 and the Yamaha restored playback and all four DINCHECK events. The electrical cause remains unconfirmed.

For the first USB test, connect the adapter's transmitting lead to FB-01 IN and its receiving lead to FB-01 THRU. With instrument 1 on channel 1, check for two audible notes and both releases using [DINCHECK](../demo/dincheck/). Its DIN jumper instructions apply only to the archived setup.
