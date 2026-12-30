# Atari MIDI bench tests

Use the BW-DOS prompt to run [DINCHECK](dincheck/) for a DIN loopback and note monitor, or [FBTEST](fbtest/) to audition the selected FB-01 bank. Each folder includes the Atari COM, checksum, source and test harness. No firmware update is included.

## Bench results, 30 December 2026

- DINCHECK passed OUT 1 to IN with both notes and releases.
- The Axiom 25 sent keys on channel 1 and pads on channel 10. Releases used Note On with velocity zero.
- The Roland SC-55 played both DINCHECK notes from OUT 1.
- The Yamaha FB-01 played directly from the Axiom. FBTEST was silent from OUT 1 across the channel scan. The cause remains open.

## Next test

Connect Pico OUT 1 to FB-01 IN and FB-01 THRU to Pico IN. Leave FB-01 OUT disconnected. Run DINCHECK and record both the Atari result and whether the Yamaha sounds. A pass confirms the returned note messages. It cannot tell us whether the Yamaha tone generator acted on them. If the return fails, check the second cable separately with the direct loopback.
