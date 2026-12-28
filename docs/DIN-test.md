# VGAGM 0.9.2 • DIN bench test

The new firmware works with the existing VGAGM client. Use the existing 0.9.0 VGAGM.COM and PICOHD.IMG. Keep the Atari SIO jumpers and VGA wiring unchanged.

1. With external supplies disconnected and USB power override J16 open, install [the diagnostic UF2](../firmware/0.9.2/atari_sio_updater.uf2) by USB BOOTSEL. Check v0.9.2 on VGA. The [board manual](picoMIDI_manual-2.pdf) shows the 4050, output current loop and optocoupler pull-up on VBUS. Use USB only for the Pico board during this test. Never bridge USB to an external supply.
2. Use OUT 1 (TX 04) to GAIA MIDI IN and GAIA MIDI OUT to IN (RX 05). Leave OUT 2 (TX 08) and THRU unused. Disable GAIA Soft Thru. Listen directly at the GAIA at low volume. Check that a local key sounds.
3. Run D2:>MUSIC>VGAGM.COM. Wait for IDLE. Press T once. This sends middle C on channel 1, middle C on 2 and note 36 on 10 at velocity 72, each for half a second. It ignores mutes, profiles and song files. X cancels. No patch change or reset is sent.
4. Play a few separate keys on the GAIA. Watch the yellow DIN line. Press S once and wait for IDLE. Take a photo of VGA.

| Field | Meaning |
|---|---|
| TX | Bytes submitted to UART1 since boot. T adds 18 and S adds 6. This cannot prove electrical delivery. |
| RX | Raw input bytes sampled during VGAGM, including active sensing and clock. |
| 9x | Note On status bytes, including velocity zero. Running status may cover several notes. |
| ERR | UART data register error flags observed, including overrun. |
| ECHO | The inquiry itself returned during the scan. Check routing and Soft Thru. A valid device reply is separate. |

If inconclusive, disconnect both GAIA leads with power off. Loop a single DIN cable directly from picoMIDI OUT 1 to IN. Leave THRU and OUT 2 disconnected. Launch VGAGM and press S. Expect ECHO with six received bytes and no errors for that scan. GM fallback is normal here. Try the second cable separately if needed. This exercises both directions together. Failure alone cannot distinguish input from output.

If T sounds but playback fails, press G, then B until CHECK.MID, then P. Watch TX and the 16 activity bars. Check for mutes, file load errors and the correct SD root /MIDI folder. See [player instructions](VGAGM.md). To revert use [0.9.0 UF2](../firmware/0.9.0/atari_sio_updater.uf2).
