# VGAGM • Behringer RD-6 • Pico firmware 0.9.6

Use VGAGM in single-profile mode. The existing 0.9.5 native-row VGAGM.COM works. All timing, note translation and bank storage run on the Pico 2 W. The Atari sends keystrokes and displays status. Classic VGAMULTI is unchanged.

## First sound

1. Stop playback with X. For the first test, connect only MusoMIDI DIN OUT 1 to RD-6 MIDI IN. Listen to the RD-6 phones or mix output at low volume. The DIN cable carries control data only.
2. Select Pattern Play, stop the hardware sequencer and set the RD-6 receive channel to 10. Hold FUNCTION and press PATTERN GROUP to enter channel setup. Use PATTERN GROUP to select receive and step 10 to set the channel. Check the panel indications for your firmware.
3. Launch VGAGM. If the identity scan is pending, press D for General MIDI. Press 0 (zero) for the RD-6 editor. The RD-6 uses manual configuration. No identity response is required.
4. Check CH10, then press 1 and T for the kick. Try 2 and T for the snare. H cycles the destination if your unit uses another channel. Start with 10 to avoid other GM instruments.
5. In PICO GRID mode on a blank slot, press 1, then Space to set step 1. Press K three times and Space to set step 5. Repeat for 9 and 13. P starts, X stops. Press W to keep the bank. No audio files or preset beats are required.

## Choose one playback source

| Source | Operation |
|---|---|
| Pico grid | The Pico sends individual drum notes at sixteenth-note intervals. Leave the RD-6 internal sequence stopped. No MIDI Clock is transmitted. |
| DIN clock | While stopped press G. Select a pattern or chain on the RD-6 itself. Set its sync source to MIDI DIN using PATTERN GROUP + WRITE/NEXT, then step 2. P sends Start and 24 clock pulses per quarter note, X sends Stop and R sends Continue. No grid notes are sent. Other devices on this bus can also respond to transport. |
| MIDI file | Inside the editor press D to show FILE CH10 RD6, then W to remember it. Press 0 to return to files and Return to play. Only source channel 10 changes. The destination is the editor channel. D in the editor toggles this back to GM. |

These modes do not overlay a pattern onto a playing file. Stop first to switch. If using an SC-55 on the same DIN chain, disable its receive part on the RD-6 channel to avoid doubled drums. Reserve that channel exclusively for the RD-6. The player cannot independently address two receivers listening on the same channel. The solo file switch is global across single profiles and independent of the rack. Channel 10 mute still applies to files. The grid uses its own channel and ignores file mutes.

## Editing while stopped

| Keys | Operation |
|---|---|
| 1–4 | Kick 36, snare 40, low tom 45, high tom 50 |
| 5–8 | Open hat 46, closed hat 42, cymbal 51, clap 39 |
| 9 | Accent lane. Raises note velocity from 85 to 127. The audible response depends on the unit. |
| J / K | Move left or right, wrapping across 16 steps |
| Space | Toggle and advance. Hats exclude each other, as do cymbal and clap. Match the CY/CL switch on the unit. |
| L | Set length through the selected step. Later hits are retained but silent. |
| M / N | Previous or next slot, wrapping 01–32. Resets the chain to this slot. |
| E | Extend the inclusive chain end. After 32 it returns to the start slot. P loops the range. |
| C / U | Copy the current slot, then paste over the destination, including length and accents |
| Z twice | Clear the current Pico slot in RAM. W makes this permanent. |
| Comma / full stop | Reduce or increase tempo by 1 BPM, range 40–240 |
| P / X / R | Start from the beginning, stop, continue. Editing can reset the step position. |
| 0 / Esc | Stop and return to the browser, or stop and exit VGAGM |

The Atari grid uses 1–9, A–F, 0 for steps 1–16. The VGA grid shows decimal positions and a green playhead. Its display refresh depends on SIO. The Pico timer runs independently. After about 2.5 seconds without player polling, the timer releases active hits or sends transport Stop.

W saves all 32 slots, chain limits, tempo, channel and file mapping to alternating /PROFILES/RD6.A and RD6.B records on the physical SD card. The Pico reads each save back and checks it. The next cold launch uses the newest valid record. Clock mode is deliberately not restored on cold boot. Unsaved edits are lost on power-off. These banks are separate from the RD-6 internal memory. No SysEx writes, remote pattern selection, knob automation or live recording are implemented.

GM file translation follows [rd6.json](../profiles/rd6.json). For example, 35 maps to 36 and 38 to 40. Both note-on and note-off use the same mapping. Unmapped percussion and non-note channel 10 events are dropped in RD-6 mode.

References • [RD-6 Quick Start Guide, setup and MIDI table](https://heliart.ee/static/custom/File/Tooteinfo/quick_start/Behringer_RD-6_QSG.pdf) · [Sweetwater setup](https://www.sweetwater.com/sweetcare/articles/behringer-rd-6-setup-guide/)
