# MIDITrack III for picoMIDI · 0.9.16 preview

> **DESK recovery notice** — The original 0.9.14–0.9.16 launcher can truncate selected programs. Before launching anything, install the [corrected DESK.COM](../firmware/0.9.16/desk-fix/DESK.COM) in D2:>TOOLS. Restore affected programs from clean copies or use a corrected factory image on a spare card. Back up all four drives first. The firmware alone cannot fix this.

This is a new Studio implementation of the recording workflow described in the 1986 Hybrid Arts manual. It runs without the original disk or MIDIMate. The Atari handles keys and shows the 16 track meters. The Pico 2 W drives VGA, USB mouse, DIN IN, DIN OUT 1 and the SD card.

## Install on an existing 0.9.14 or 0.9.15 desktop

Back up the card. Check PICOUPD READY on an existing A/B installation. Use the matching 0.9.16 ATARISIO.UPD in the physical UPDATE directory. End sharing, run PICOUPD, confirm the candidate and verify the version after restart. On 0.9.15 replace DESK and any damaged applications. On 0.9.14, from the same build's picoMIDI-D2.zip, import **D2/MUSIC/MIDITRAK.COM** and **D2/TOOLS/DESK.COM** into an offline copy of the BW-DOS image. Keep your existing drives. The factory image replaces all four.

Run MIDITRAK or open DESK and choose the last Studio row. Start with a short test on a backup. There has been no physical hardware acceptance test.

## MIDI devices and drum editing

Select any track. Click **! MIDI** or press **!** to cycle through MIDI, SH-01, SC-55, EMT-10 and RD-6 on both displays. Labels last for this session and reset on New or Open. They send no setup messages and impose no note or channel restrictions. Use C to match the receiver channel. All parts share DIN OUT 1. Configure receivers so only the intended instrument listens on each channel.

For the RD-6, use **MIDIBEAT** as the main eight-lane drum editor. MIDIDRUM is the separate clip tool. Start with track 10 on channel 10. Save with W, then open that copy in MIDIBEAT with Tab and Return. Edit a hit, save another copy, then open the newest file in MIDITRAK or MIDIEDIT. Channel 10 note 38 stays 38 even though the RD-6 grid only plays 40 for snare. Other synth parts, controllers, program changes and SysEx remain in the file. Check receiver settings before general playback.

MIDIBEAT and MIDIEDIT operate by channel. New hits go to the first matching note track, preferring kit notes in MIDIBEAT. If multiple tracks share a channel, edit in MIDITRAK for exact track selection. Format 1 preserves separate tracks. New grid songs use format 0 and split by channel when opened in MIDITRAK.

## First take

1. Select a row on VGA. A new song starts at 120 BPM with one MIDI channel per track. Channel 10 can drive an RD-6. This sequencer passes all note numbers through, so use the appropriate kit notes.
2. Press R and play the DIN keyboard. X stops and closes held notes. Press 0 then Space to listen. Select another row and press R to overdub while earlier tracks play.
3. Click an empty cell in the bottom strip to add a note. Click an occupied cell to pick its pitch and velocity. Right-click to delete the displayed note. The yellow cell follows the cue or transport. The strip shows one pitch per cell even when several notes sound together.
4. W saves a new verified EDITnnnn.MID under the physical /MIDI directory. Tab opens the library. Pick the file and click Open or press Return. Reopen it and compare track and note counts.

## Controls

| Keys | Operation |
|---|---|
| Minus / equals, C | Select track and cycle its output channel. Channel 00 means mixed. C rewrites all channel events on that track. |
| M, S | Mute or solo. Click the mix column to toggle mute. Mute takes priority. A mix change releases sounding notes. |
| 1–3 twice, 4–6 | Store three session mute presets and recall them. |
| Space, X, R | Play from the cue, stop, record an overdub. Stop before editing. |
| 0, + / *, J / K | Rewind, move a step back or forward, move four beats back or forward. |
| G, Z / A, B / V | Cycle step size, change pitch, change velocity. Grid divisions are 1, 2, 4 or 8 per quarter, plus single ticks. |
| Return or E, D | Insert a note one step long and advance, or delete the matching pitch in the current cell. Step back to layer a chord. |
| / and 9 | Find the previous or next note on the selected track. |
| I, O, L, P | Set IN and OUT at the cursor. Loop repeats [IN, OUT). Punch records an additive take only within those markers and stops at OUT. Start before IN for a lead-in. |
| Q, 7 / T | Quantise note starts on the selected track while retaining durations, or transpose down / up a semitone. |
| 8, U | Mark a source, select a destination and press 8 again to merge channel events. U reverses the last edit, including a merge or take. Save and attempted load reuse undo storage. |
| F | Capture and monitor notes only. This filters controllers, pressure, bend and program changes on input. |
| < / >, comma / full stop | Change fixed BPM by one or ten. Repeat to replace a loaded tempo map. Playback supports 2–750 BPM. MIDI export requires at least 4 BPM. |
| Y | Cycle INT, OUT and EXT. OUT sends transport and 24 clocks per quarter plus sixteenth-note position on a nonzero start. In EXT, arm Play or Record before sending Start or Continue. Start rewinds. Send song position before Continue for playback. |
| N, Tab, W, Esc | New, browse, save copy, quit. Use + / * for file pages and Tab to cancel. Repeat a prompted action to discard edits. H changes display mode when stopped. |

## Scope and file limits

New songs use 24 PPQ. Imports keep their PPQ. Format 0 splits by channel. Format 1 accepts 16 tracks, or 17 with a metadata-only conductor first. Save writes 16 separate format-1 tracks. The SDK accepts up to 1,536 events including metadata, and 16 KiB per MIDI file. Adding track chunks can push a full import over the export limit. Failed opens retain the current song. Save creates a new name and checks every byte. A failed write may leave an incomplete copy.

Transport markers, mute, solo, presets and empty-track channel settings are session controls. SysEx is preserved in files but not sent. Seeking does not reconstruct earlier program, controller or held-note state. For a complete performance start at zero. Use one external clock source and avoid routing MIDI OUT back to IN.

The original proprietary song disks, Jump/Return chains, multiple-computer sync, named-track editing and original large event capacity are outside this preview. The ATR, ATX and manual are reference material and are not distributed.
