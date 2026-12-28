# DIN release audit · 0.9.4

The release uses GP4 for OUT 1, GP5 for IN and GP8 for optional THRU. Channel voice, system and SysEx messages go through UART1. The four-byte records in the SIO interface carry an event type and up to three MIDI bytes. Only message bytes reach the instrument. No adapter discovery, port negotiation or simulated connection is used. Readiness describes the firmware, not the attached instrument.

## D2 music inventory

| Applications | Purpose |
|---|---|
| AXIOM, AXREC, AXSTUDIO | Controller and sequencer |
| PIANO, PIANOTUT, CHORDTUT, SONGTUT | Keyboard and tutors |
| GAIADIAG, GAIADUMP, GAIAEDIT, GAIALIB, GAIASTUD, GAIAVIEW | GAIA controls and data |
| MIDIDEV, MIDIMON, MIDIDRUM, MIDISFX, MIDISONG, MIDISYN | Profiles, monitoring and performance |
| JUKEBOX, MULTI, PICOMIDI, RMTMIDI | Playback and routing |
| VGAGAIA, VGAGM, VGAMULTI, VGAMUSIC, VGAPLAY, VGASAA | VGA applications |

Device profiles and routing rules still vary by program. The service sends supported external MIDI over DIN. File operations, local diagnostics and Atari audio do not need to transmit notes.

## Compatibility

- D2-DIN.zip has eight revised music applications, classic VGAMULTI and TOOLS/PICOBUS.COM. Import the MUSIC and TOOLS contents into their existing D2 folders. Do not create an extra D2 folder inside the image.
- PICOBUS checks the DIN! signature on SIO command $55. Install it with the matching firmware. Custom clients checking the previous signature must update bytes 0 through 3 to 44 49 4E 21 in hex. State remains at byte 4.
- The current release tree excludes previous player builds. Historical builds remain in Git history. The conversion and validation scripts match obsolete upstream names solely to remove them or reject regressions. Power, BOOTSEL, unrelated BW-DOS clock utilities and SDK dependencies are separate from the MIDI interface.
- Hardware sign-off remains open. Check PICOBUS, the SC-55 test notes and playback in VGAGM, input in MIDIMON and the two displays in VGAMULTI. Use the appropriate rack for VGAMULTI because it changes SC-55 receive settings.
