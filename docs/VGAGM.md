# VGAGM 0.9.2 • Atari browser and visualiser
[VGAMULTI routing guide](VGAMULTI.md) · [Atari screen preview](Atari-views.png)


[Install 0.9.2 UF2](../firmware/0.9.2/atari_sio_updater.uf2) with the existing [0.9.0 client](../firmware/0.9.0/VGAGM.COM). If already running 0.9.0, leave the SD card and disk image intact. For silent output, use [the direct DIN test](DIN-test.md).

![Simulated Atari file browser and visualiser](Atari-views.png)

These are two views of the same Atari screen. The preview uses the firmware's 40-column rows with simulated names and levels, approximate colours and a substitute font. Tab or V switches views while the song continues. Allow a screen refresh for changes over SIO. The selection stays in place. VGA remains on the device and routing display, including DIN activity, device ID, program numbers, GM labels, velocity and mute status. The VGA labels follow standard program assignments. Custom patches may sound different.

Open /MIDI on the physical SD card by launching VGAGM. Folders appear first, followed by .MID and .MIDI files in card order. The selector covers /MIDI and one folder level, with up to 64 folders and 64 files per listing subject to the underlying name buffer and directory scan limit. MAX means entries may be missing. Long names are abbreviated on screen. X stops playback before selecting another song or editing routes. The timer shows wall time since playback started.


Use one instrument on DIN OUT 1. The Atari is the keyboard and primary screen. VGA shows a separate 16-channel monitor and profile details. The 0.8.5 milestone branch retains the previous build.

## Install

1. Back up your card. Copy the new VGAGM.COM into D2:>MUSIC with the image manager on a copy of your image, or use the supplied clean PICOHD.IMG on a spare card. The clean image replaces all four drives. Keep your existing SD extras. Merge the MIDI directory into the physical SD root, outside PICOHD.IMG. Leave the card writable.
2. Install the matching Pico 2 W UF2 by USB BOOTSEL with other supplies disconnected. The alternative ATARISIO.UPD is for an already provisioned A/B system only. Do not repartition to try this player. Firmware alone does not install the Atari client.
3. With equipment off, connect picoMIDI OUT 1 to GAIA MIDI IN and GAIA MIDI OUT to picoMIDI IN. Use DIN, leave OUT 2 unused and turn GAIA Soft Thru off. Listen at the GAIA headphone or audio output. Start at low volume.
4. Turn the GAIA on first. Start the Pico, then boot BW-DOS with OPTION. Run D2:>MUSIC>VGAGM.COM. The new client works on firmware 0.9.0 and 0.9.2. The older PICOMIDI utility stays separate.
5. Look for ROLAND GAIA SH-01, AUTO and the hexadecimal ID. Press S to retry or G to choose the GAIA manually. D selects generic GM. Press R to request the synth channel. If unanswered, use H to match the GAIA RX/TX setting. W saves it.
6. With GAIA RX/TX set to 1, highlight CHECK.MID. Return plays six notes on channels 2, 3, 4, 5 and 10. Try RIDGE.MID next. Neither file sends a reset. If needed, Y explicitly sends the selected profile command. The supplied GAIA profile sends GM2 System On, which can change the sound setup. Save your work on the synth first.
7. With playback stopped, use K then M to mute input 2. Press W, exit and relaunch. Check that channel 2 is still muted, then unmute and save. If you hear the drums but no melody, check the displayed routes and the synth channel.

## Controls

| Key | Operation |
|---|---|
| S / G / D | Scan / manual GAIA / generic GM |
| R / H | Read GAIA System / cycle the synth channel indicator locally |
| U | Cycle the local SysEx device ID. A fresh identity reply takes precedence. |
| Tab or V | Switch between file list and 16 velocity meters |
| + / - or B / F | Next / previous entry |
| < / > | Back / forward 14 entries |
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

This is an experimental single-device build. The tests exercise simulated replies, settings recovery, routing, the Atari client and the SMF parser. A physical GAIA and SD write test is still required.
