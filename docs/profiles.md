# Instruments and discovery

Use **S** with playback stopped. A Universal Identity Request goes to all
device IDs. The receiver checks the manufacturer, family and model bytes,
separately from the unit ID and firmware revision. A second probe asks the
FB-01 for a Yamaha identification dump. The two windows are 800 ms each.
A scan replaces automatic entries and preserves manual built-in selections.
Repeated copies of one model share a profile. The most recent unmatched
reply remains on screen until K or a new scan.

**OUT → IN and THRU → IN distribute commands.** They do not combine replies.
Connect each responding instrument's OUT to a MIDI merger feeding the Pico
IN, or test one instrument at a time and retain manual selections. An input-only
unit can never report itself. An identity alone cannot reveal its voice list.
A device with SysEx disabled may also be silent. Avoid a MIDI echo loop.

| Profile | Detection | Default policy |
|---|---|---|
| Roland GAIA SH-01 | Universal key 41 41 02 00 00 | Source 1 to channel 1, below EMT-10 |
| Yamaha FB-01 | Yamaha ID request, system channel 1, check length and checksum | Source 2 to channel 2 |
| Yamaha EMT-10 | Manual | Source 1 only, 12 program mappings |
| Behringer RD-6 | Manual | Source 10, translate GM percussion to the configured triggers |
| Roland Sound Canvas SC-55 | Manual | Same-channel fallback on 1–16 |

The FB-01 decoder needs a real dump for confirmation. Set its system channel
in fb01.json (zero-based device field). Its optional read-config action sends
a request only. No editor or dump storage is included. The controller and voice
descriptions are summaries, not complete preset libraries.

### Shared DIN behaviour

The highest priority enabled match wins each source. Other sources are muted.
All modules on OUT 1 hear the same cable. Set their receive channels or use
filters. For the familiar trio, enable EMT-10, RD-6 and SC-55. Set Yamaha
to channel 1 with Omni off and RD-6 to channel 10. Select SC-55 and check
its ID is 17 (wire 10 hex), Rx SysEx is on and its part map is standard.
The **split** action disables SC-55 parts 1 and 10. **Restore** sets them
back to channels 1 and 10. Press A to choose and Y to transmit. This is
manual and changes the unit's settings. It cannot restore a custom map.
Exit does not restore it. If using the FB-01 too, isolate channel 2 on the
SC-55. GAIA and EMT-10 on channel 1 also need separate filtering or a
different receive assignment. No independent port selection is implied.

### Add an unknown instrument without reflashing

An example display of `ID 17 KEY 7D 01 02 03 04` means the device ID is
hex 17 and the manufacturer is 7D. Use the manufacturer as the directory and
the last four key bytes in received order as the filename. For a three-byte
manufacturer such as 00 01 02, use directory 000102. Omit spaces.

Copy [EXAMPLE.CFG](../profiles/EXAMPLE.CFG) to
`/PROFILES/7D/01020304.CFG` on the FAT card for this illustrative key.
Replace its contents using the manufacturer's implementation chart and
scan again. The example is a controller with no sound generator.

Use plain ASCII, LF or CRLF, under 448 bytes, eight nonempty lines.

| Line | Value |
|---|---|
| 1 | Display name, maximum 20 characters |
| 2 | controller, module, drums or synth+keyboard |
| 3 | Voices, banks or description of sound generation |
| 4 | Keyboard, controls and receive settings |
| 5 | SysEx capabilities and meaning of the optional action |
| 6 | Four hex digits for source channels, 0001 for 1, 0200 for 10, FFFF for all, 0000 required for controllers |
| 7 | Decimal output channel 1–16 or 0 to preserve source |
| 8 | A dash to disable sending, or one documented F0 ... F7 message of at most 32 bytes. Lowercase id inserts the replying unit's ID. Supply any required checksum yourself. |

Up to three additional identities fit in RAM. They use priority 60, pass
programs and notes unchanged and require Y to send the optional action.
Missing, invalid and over-capacity entries use the same unknown prompt.
A controller profile supplies information only. Use L with a separate
enabled output profile to hear a keyboard.

### Built-in configurations

Edit the five JSON files and rebuild for custom note maps, program translation,
probe bytes or multiple actions. Use null identity for manual-only recognition.
The generator accepts one- and three-byte manufacturers plus four family/model
bytes. For GS DT1 actions, sum computes the Roland address/data checksum.
The firmware omits embedded song SysEx during profile playback. Only load
trusted configurations. Do not assign a guessed identity to a preset.

Protocol references include the [Roland SH-01 MIDI implementation, p. 7](https://static.roland.com/assets/media/pdf/SH-01_MI.pdf),
[Yamaha FB-01 owner's manual, pp. 51–56](https://www.opl3.com/wp-content/uploads/2018/11/FB01E.pdf),
[EMT-10 guide](https://ru.yamaha.com/files/download/other_assets/2/320652/EMT10E.PDF),
[RD-6 quick start guide](https://mediadl.musictribe.com/media/PLM/data/docs/RD-6/RD-6_QSG_WW.pdf)
and [SC-55 manual](https://cdn.roland.com/assets/media/pdf/SC-55_OM.pdf).
