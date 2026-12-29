# picoMIDI 0.9.16 · Studio MIDI editing

> **DESK recovery notice** — The original 0.9.14–0.9.16 launcher can truncate selected programs. Before launching anything, install the [corrected DESK.COM](../0.9.16/desk-fix/DESK.COM) in D2:>TOOLS. Restore affected programs from clean copies or use a corrected factory image on a spare card. Back up all four drives first. The firmware alone cannot fix this.

[ATARISIO.UPD](https://raw.githubusercontent.com/royedmund/picoMIDI/miditrack/firmware/0.9.16/ATARISIO.UPD) · [SHA256SUMS](SHA256SUMS) · [Build and tests](https://github.com/royedmund/picoMIDI/actions/runs/52485211492) · [Controls](../../sdk/MIDITrack.md)

For the existing 0.9.15 A/B desktop, replace DESK and restore any damaged applications. Back up the card and check PICOUPD READY. Place ATARISIO.UPD in the physical SD card UPDATE folder, end sharing and run PICOUPD. Confirm only the expected 000.009.016 candidate. Keep power connected through restart and check the running version.

Choose a track in MIDITRAK. Click ! MIDI for a session label. C sets the output channel independently. Use MIDIBEAT for the RD-6 grid on channel 10. Save a copy with W and open it with Tab in MIDITRAK or MIDIEDIT. The grid leaves unsupported MIDI events in the file. Test with a short copy first.

The build passed automated tests including the three-editor round trip. Hardware acceptance is pending.
