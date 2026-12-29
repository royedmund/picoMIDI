# MIDITrack III · 0.9.15 development build

> **DESK recovery notice** — The original 0.9.14–0.9.16 launcher can truncate selected programs. Before launching anything, install the [corrected DESK.COM](../0.9.16/desk-fix/DESK.COM) in D2:>TOOLS. Restore affected programs from clean copies or use a corrected factory image on a spare card. Back up all four drives first. The firmware alone cannot fix this.

[Controls and file limits](../../sdk/MIDITrack.md) · [Build and tests](https://github.com/royedmund/picoMIDI/actions/runs/52472413827) · [SHA256SUMS](SHA256SUMS)

For an existing picoMIDI 0.9.14 A/B desktop, keep your working image and all four drives. These are individual files from the [same source revision](https://github.com/royedmund/picoMIDI/commit/00f4da18a9f55fec4b99e9e38f57dc7f65c5b21b). You do not need a Windows installer.

| Download | Destination |
|---|---|
| [ATARISIO.UPD](https://raw.githubusercontent.com/royedmund/picoMIDI/miditrack/firmware/0.9.15/ATARISIO.UPD) | Physical SD card, UPDATE folder |
| [MIDITRAK.COM](https://raw.githubusercontent.com/royedmund/picoMIDI/miditrack/firmware/0.9.15/MIDITRAK.COM) | D2:>MUSIC inside the BW-DOS image |
| [DESK.COM](https://raw.githubusercontent.com/royedmund/picoMIDI/miditrack/firmware/0.9.15/DESK.COM) | D2:>TOOLS inside the BW-DOS image |

1. Back up your SD card. Confirm **PICOUPD READY** and a valid A/B target. If unavailable, leave the installation unchanged.
2. Put the update in UPDATE. End sharing. Use PICOUPD to check for candidate **000.009.015**, then confirm on the Atari. Keep power connected through restart and check the running version.
3. With the image offline, import the two Atari files above into their D2 folders. Boot the updated copy. Run **MIDITRAK** directly or select the last row in DESK's Studio tab.
4. Try step entry and playback first. Check the track meters on the Atari, then record a short DIN take and save and reopen it from /MIDI. Test external clock separately.

## Verification

GitHub Actions ran the host tests, emulated the five Atari clients, checked DESK's 45 paths, validated the factory disk and built the Pico firmware. The update payload was compared against its embedded SHA-256 digest and the Atari programs against the D2 manifest. The screenshot shows a host-rendered test pattern. Physical USB, SIO, DIN timing and flash installation remain untested.

![MIDITrack VGA during a test loop](MIDITRAK.png)
