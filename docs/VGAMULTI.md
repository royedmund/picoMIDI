# VGAMULTI on picoMIDI 0.9.2

For the first GAIA test, keep the current SD card. Install [firmware](../firmware/0.9.2/atari_sio_updater.uf2) following the [DIN test guide](DIN-test.md). Start VGAGM. At idle, A switches modes and scans again. Wait for VGAMULTI on VGA. G selects GAIA if identification times out. T sends three short test notes at low velocity, independent of the selected file and all channel settings.

For direct launch, replace the legacy D2:>MUSIC>VGAMULTI.COM with [VGAMULTI.COM](../firmware/0.9.2/VGAMULTI.COM) using the image manager on a backup copy. The old client still calls the legacy interface. The optional [fresh disk](../firmware/0.9.2/PICOHD.zip) includes both launchers and replaces every drive. Keep your physical SD /MIDI and /PROFILES folders.

## Two displays

![Simulated VGAMULTI routing table](VGAMULTI.png)

Preview rendered from the display rows using simulated events and a substitute font.

The Atari starts in the [file browser](VGAGM.md). Press Return to open a folder or play a track. Tab or V toggles the 16-channel visualiser while music continues. X stops. VGA keeps the routing table, instrument names, output channels, DIN traffic and current profile visible in either view. Note velocities reflect MIDI events. They cannot confirm that the instrument produced sound.

## Set up a rig while stopped

| Key | Action |
|---|---|
| J / K | Select the previous or next source channel |
| N | Cycle the selected source through Profile, SC-55, EMT-10, RD-6, FB-01 and GAIA. This sets its initial output channel. |
| O / I | Change output channel or return to the original channel |
| M | Mute or unmute the source |
| Z | Set the three-module split, retaining mutes |
| W | Write and read back the current multi-device setup |
| Q | Build a shuffled queue of up to 14 files across /MIDI, including subfolders. Return plays from the selection. X stops or cancels. |
| L | In the visualiser, toggle repeat for a track or queue. In the browser, return to the root. |
| E | Toggle skipping failed files when a later entry exists |
| A | Return to solo mode and rescan. Save first. |

Start with **Profile** on all rows for a single GAIA. The first multi session inherits the primary profile's solo settings. A scan uses the first valid identity reply. Device ID addresses SysEx. A MIDI note selects a channel, so the connected receivers must listen on the assigned channels. Only the primary device uses the SD CFG and Y command. Additional targets use the repository's built-in module tables. Selection never sends a module reset or reconfigures hardware.

Z assigns source 1 to EMT-10 on channel 1, source 10 to RD-6 on channel 10 and the rest to SC-55 on their own channels. Set the SC-55 to ignore 1 and 10 and turn off omni reception on the other modules. Use THRU or a splitter from OUT 1. OUT 2 remains the optional input THRU. All devices on this one bus hear the same bytes. SHARED CHANNEL reports duplicate software destinations. It cannot detect external receiver overlap.

The EMT-10 table translates matching GM programs to its 12 voices and drops unsupported program changes. RD-6 translates supported note numbers including note-offs, drops unmapped notes and suppresses program changes. FB-01 defaults to channel 2 and expects compatible instrument settings. SC-55 and GAIA use source channels by default. Names follow program numbers and may differ from custom patches.

The primary identity selects a pair of files under /PROFILES, e.g. 41/41020000.M0 and .M1 for GAIA. They keep assignments, channel maps, mutes, ID, revision, synth channel, repeat and skip. W alternates copies and verifies each write. Solo .A and .B files stay separate. Recalling another device, rescanning or leaving the mode discards unsaved edits.
