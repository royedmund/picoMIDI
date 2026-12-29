# VGAGM 0.9.9 development build

The Atari shows the active profile, device details, all 16 input and output routes, program names, mute flags and horizontal activity bars. The highlighted row follows J/K. The VGA monitor starts on Player. Press Tab or V to switch to Files and back. You can check both screens during playback. X stops playback before a selection or routing change.

## Play or prepare a song

1. Press Tab. Use the arrow keys to highlight a folder or song. Return enters a folder. Backspace goes back and restores the folder highlight.
2. Return on a song starts playback and shows Player. To prepare a song silently, press Space instead. The highlighted song stays selected and Player shows its name.
3. J/K select a source, O changes its destination and M toggles mute. P plays the selected song. W saves the **device or rack profile**, shared by other tracks using it. It never edits the song on disk.
4. While stopped in solo mode, 0 opens the [RD-6 editor](RD6.md) on VGA. Press 0 again to return. Tab is reserved for Player and Files outside that editor.

Open /MIDI on the physical SD card by launching VGAGM. Folders appear first, followed by .MID and .MIDI files in card order. The selector covers /MIDI and one folder level, with up to 64 folders and 64 files per listing subject to the underlying name buffer and directory scan limit. MAX means entries may be missing. Long names are abbreviated on screen. X stops playback before selecting another song or editing routes. The timer shows wall time since playback started.


Use one instrument on DIN OUT 1. The Atari supplies the keyboard and instrument panel. VGA handles interaction. The 0.8.5 milestone branch retains the previous build.

## Install

1. Back up your card. Build the 0.9.9 client and firmware together. On an existing disk copy the new client to D2:>MUSIC. Keep your existing SD extras. Merge the MIDI directory into the physical SD root, outside PICOHD.IMG. Leave the card writable.
2. Install the matching Pico 2 W UF2 by USB BOOTSEL with other supplies disconnected. The alternative ATARISIO.UPD is for an already provisioned A/B system only. Do not repartition to try this player. Firmware alone does not install the Atari client.
3. With equipment off, connect picoMIDI OUT 1 to GAIA MIDI IN and GAIA MIDI OUT to picoMIDI IN. Use DIN, leave OUT 2 unused and turn GAIA Soft Thru off. Listen at the GAIA headphone or audio output. Start at low volume.
4. Turn the GAIA on first. Start the Pico, then boot BW-DOS with OPTION. Run D2:>MUSIC>VGAGM.COM.
5. Look for ROLAND GAIA SH-01, AUTO and the hexadecimal ID. Press S to retry or G to choose the GAIA manually. D selects generic GM. Press R to request the synth channel. If unanswered, use H to match the GAIA RX/TX setting. W saves it.
6. Select a known file from your card and press Return. If needed, Y explicitly sends the selected profile command. The supplied GAIA profile sends GM2 System On, which can change the sound setup. Save your work on the synth first.
7. With playback stopped, use K then M to mute input 2. Press W, exit and relaunch. Check that channel 2 is still muted, then unmute and save. If you hear the drums but no melody, check the displayed routes and the synth channel.

## Controls

| Key | Operation |
|---|---|
| S / G / D | Scan / manual GAIA / generic GM |
| R / H | Read GAIA System / cycle the synth channel indicator locally |
| U | Cycle the local SysEx device ID. A fresh identity reply takes precedence. |
| Tab or V | Switch VGA between Files and Player |
| Up / Down or - / = or F / B | Previous / next entry |
| Left / Right or + / * or < / > | Back / forward 14 entries |
| Space | Select for routing without playing |
| Return or P | Open folder or play selection |
| Backspace / L | Parent / refresh root |
| T | Direct note test when stopped |
| X / Esc | Stop / stop and exit |
| J / K | Previous / next source |
| O / I | Cycle destination / restore this source's original channel |
| M / W | Toggle mute / write and verify all settings |
| Y | Send the single configured SysEx action while stopped |

Stop playback before editing. Save changes before switching devices or scanning. H and U do not write settings to the instrument. Mapping multiple sources to one destination combines program changes and controllers. PATCH shows one-based program numbers and the bars show recent incoming note velocities after muting. The display refreshes over SIO, so this is not an audio meter.

## Identity and profiles

On launch the Pico sends universal identity request F0 7E 7F 06 01 F7 and accepts the first valid reply within about one second. Roland's manufacturer, family and member bytes are 41 41 02 00 00. The device ID is a separate byte, normally 10–1F hex. No reply selects GM. An unknown reply gets its own editable generic profile. GM fallback cannot make an instrument GM compatible.

The physical SD folder is PROFILES. A GAIA uses PROFILES/41/41020000.CFG. The generic fallback uses PROFILES/GM/00000000.CFG. An extended manufacturer ID uses six hex digits for the folder. Existing CFGs are read on selection. Missing CFGs are created with defaults. Each model shares one setup, even when its ID changes. The .A and .B files are alternating checksummed setup records containing the identity, revision, detection source, synth channel, destination map and mute bits. A valid saved map overrides the CFG defaults. Back up both files before resetting them. After a save failure, retain power until activity stops and check the card.

Each CFG uses eight ASCII lines. Use the supplied GAIA.CFG as a reference. The first five are name (20 characters max), role, voices, control hints and SysEx hints. The remaining lines are the initial hex source mask, destination (0 preserves channels), and one complete hex SysEx frame up to 32 bytes or a dash. Lowercase id inserts the unit byte. Use only trusted commands with the correct checksum. Firmware does not send file-embedded SysEx in VGAGM. Custom profile commands require Y.

Roland's SH-01 Owner's Manual describes 15 GM2 PCM parts plus one synth. The synth RX/TX channel is unavailable for the corresponding GM2 part. Choose an unused channel on the instrument or remap a source with O. R requests the fixed 110-byte System block at 01 00 00 00, checks model, ID, length and checksum, and reads offset 11 hex. This is a read-only request. See SH-01 MIDI Implementation pp. 4, 7–9. No patch dumps are installed.

See also the [profile rack](Profile-rack.md). The tests exercise simulated replies, settings recovery, routing, the Atari client and the SMF parser. A physical GAIA and SD write test is still required.

## How the display works

The Pico keeps two 80 × 30 text pages. Each row stores 80 glyph codes and one colour. A third copy tracks the last displayed cells. The renderer compares the selected page to that copy and updates only changed glyphs in the existing RGB111 framebuffer. A 256-entry lookup expands glyph bits into packed pixels. The pages, comparison copy, padding and lookup use 8,316 bytes of the terminal's 9,600-byte comparison buffer while VGAGM owns VGA. Terminal initialisation invalidates that cache on return.

This is a software redraw into one live framebuffer. It does not wait for vertical blank. Check for visible tearing on hardware. No wiring, video clock, PIO program or DMA channel changes are needed.

The new [PD1 panel](../sdk/Display.md) requests a 64-byte configuration row and activity via AUX2 $E1. On 0.9.7 and 0.9.8 the client falls back to the older meter protocol. In that mode the Atari sends command $78 on device $6D with the key in AUX1 and $E0 in AUX2. A 40-byte reply starts with ASCII VU, followed by 16 heights (0 to 22) and 22 zero bytes. ESC uses the existing stop acknowledgement. The client paints all bars locally after one transaction. Older row clients get horizontal meters. Firmware 0.9.6 rejects $E0. The compatibility client then starts its embedded original Atari browser. The two VGA pages require 0.9.7 or newer.

## Bench checks

Start a dense file and repeatedly toggle Tab. Check timing by ear, picture stability, meter decay and highlighted filename. Stop and test page boundaries, parent, empty folders, Space, mute and play. Enter and exit the RD-6 grid. Exit to DOS, run a terminal and reopen VGAGM to check cache ownership.
