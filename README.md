# picoMIDI 0.9.6 · Atari XE and XEGS

[Setup and schematics](docs/Build-guide.md) · [Disk and terminal guide](docs/Distribution.md) · [Atari BASIC and ca65 SDK](sdk/README.md) · [Build results](https://github.com/royedmund/picoMIDI/actions/runs/52266516244)

The Atari runs BW-DOS, accepts keyboard input and displays local graphics. A Pico 2 W serves four drives over SIO, plays SD files over Midimuso DIN, handles Wi-Fi terminals and drives an independent 640 × 480 eight-colour VGA display.

**VGAGM** • Press **0** in single-profile mode while stopped to open the [RD-6 editor](docs/RD6.md). Existing 0.9.5 users can keep their hard disk. Install the 0.9.6 firmware and optionally copy the [fast browser](firmware/0.9.6/VGAGM.COM) to `D2:>MUSIC>VGAGM.COM`.

## Install the matched release

| File | Use |
|---|---|
| [PICOHD.zip](firmware/0.9.6/PICOHD.zip) | Extract PICOHD.IMG to a spare FAT32 card. Replacing a working image overwrites all four drives |
| [atari_sio_updater.uf2](firmware/0.9.6/atari_sio_updater.uf2) | Pico 2 W BOOTSEL install |
| [PICOUPD-0.9.6.zip](firmware/0.9.6/PICOUPD-0.9.6.zip) | Alternative for a provisioned A/B system. Follow the [preflight instructions](firmware/0.9.6/PICOUPD.md) |
| [SDK.zip](firmware/0.9.6/SDK.zip) | ca65 macros, BASIC library, source, examples and ATASCII listings |
| [Manifest](firmware/0.9.6/MANIFEST.json) · [Checksums](firmware/0.9.6/SHA256SUMS.txt) | Verify the image and downloaded files |

Back up the whole card first. Keep the physical MIDI, TUTOR and PROFILES directories and private WIFI.CFG. Updating firmware does not replace Atari programs. Use the 0.9.6 firmware with the new VGAGM, VT200 and MANDEL clients. The [previous 0.9.5 release](firmware/0.9.5) remains available for rollback.

## Before connecting the Atari

With all power removed, set **IN RX 05, OUT 1 TX 04, OUT 2 TX 08**. Leave the J16 override open and external power inputs disconnected for USB power. The default MIDI selectors conflict with SIO. Power the Pico and buffer first. Turn off the Atari first.

[Printable wiring sheets](docs/Bench-wiring.pdf) · [Midimuso manual](docs/picoMIDI_manual-2.pdf) · [SIO](docs/SIO.md) · [VGA header](docs/VGA.md)

| Interface | Pico assignment |
|---|---|
| SIO | GP0 TX, GP1 RX, GP2 COMMAND at 19,200 baud |
| MIDI | GP4 TX and GP5 RX at 31,250 baud. GP8 optional THRU |
| VGA | GP10 red, GP11 green, GP12 blue, GP14 VS, GP15 HS |
| SPI0 SD | GP16 MISO, GP17 CS, GP18 SCK, GP19 MOSI |

The 0.9.4 wiring sheets still apply. Expect the new firmware banner to show 0.9.6. The [setup guide](docs/Build-guide.md) includes module voltage checks and the power sequence.

## Use the system

- **MUSIC** — [VGAGM](docs/VGAGM.md) opens the Atari file browser. Tab switches to meters. C selects the [SC-55](docs/SC55.md), T tests DIN and A opens the [profile rack](docs/Profile-rack.md). [VGAMULTI](docs/VGAMULTI.md) retains the classic VGA browser and Atari meters. Use VGAGM on a solo SC-55 because VGAMULTI can disable parts 1 and 10. [Instrument profiles](profiles) · [DIN troubleshooting](docs/DIN-test.md)
- **TOOLS** — WIFISYNC, PICOUPD, file transfer, Wi-Fi setup and status. Exit transfer mode before using MIDI or a terminal.
- **COMMS** — TELNET for Atari-only 40 columns. ANSI80, TERM80 and VT200 for VGA. See the [terminal compatibility limits](docs/Distribution.md#terminals).
- **VGA** — BOXES, VGA8DIAG and [BASIC graphics examples](sdk/README.md). Launch BASIC ON then CAR at BW-DOS.

## Build and verify

Use [the PowerShell and WSL instructions](docs/Build-guide.md#windows-and-local-rebuild). With prerequisites installed, run from the repository root.

```powershell
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\Build-PicoMIDI.ps1
```

The [build](build.sh) fetches a [pinned BW-DOS platform](https://github.com/royedmund/Atari-XE-XEGS-BW-DOS/tree/3823e6216a59716bbddf589b93293d6daec8c1fd) into a temporary checkout, applies the DIN integration, compiles the SDK example and rebuilds the volumes using [the distribution list](tools/edition.py). Direct top-level CMake builds only a test. Software verification covers disk structure, the SDK bridge, terminal controls, MIDI routing and graphics. [Physical acceptance checks](docs/Distribution.md#acceptance-checks) remain outstanding.

The players build on [the original VGA applications](https://github.com/royedmund/Atari-XE-XEGS-BW-DOS/tree/3823e6216a59716bbddf589b93293d6daec8c1fd/PICO/experimental/VGA) and [Atari XE MIDI Player](https://github.com/royedmund/Atari-XE-Midi-Player).
