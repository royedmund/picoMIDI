# picoMIDI · Atari XE and XEGS

[AXFB01 0.9.18 live preview](sdk/AXFB01.md) loads an Axiom mapping and sends the FB-01 kit on launch. Save Yamaha edits first. Use the bundled DESK for this build.

> **DESK recovery notice** — The original 0.9.14–0.9.16 launcher can truncate selected programs. Before launching anything, install the [corrected DESK.COM](firmware/0.9.16/desk-fix/DESK.COM) in D2:>TOOLS. Restore affected programs from clean copies or use a corrected factory image on a spare card. Back up all four drives first. The firmware alone cannot fix this.

[BW-DOS 1.5 Atari memory map](sdk/Memory-map.md) · [Setup and schematics](docs/Build-guide.md) · [Disk and terminal guide](docs/Distribution.md) · [Atari BASIC and ca65 SDK](sdk/README.md) · [Earlier 0.9.6 build results](https://github.com/royedmund/picoMIDI/actions/runs/52266516244)

The Atari runs BW-DOS, accepts keyboard input and displays local graphics. A Pico 2 W serves four drives over SIO, plays SD files over Midimuso DIN, handles Wi-Fi terminals and drives an independent 640 × 480 eight-colour VGA display.

## MidiMuso development setup

Keep the existing Pico 2 W and MidiMuso board wiring and jumper positions. Use the [shared VGA and mouse controls](sdk/VGA-GUI.md) at 640 × 480 in eight colours. Reserve USB host for the HID mouse and keep Atari keyboard input over SIO.

Use the board’s DIN ports for MIDI at 31,250 baud. MIDI IN uses GP5 (UART1 RX). Both OUT 1 and OUT 2 select GP4 (UART1 TX), so both sockets carry the same MIDI stream. Use MIDI channels to address instruments sharing that stream. Both outputs passed [DINCHECK](demo/dincheck/) loopback individually.

Direct Yamaha FB-01 testing is paused. The Roland SC-55 THRU route passed the bench test. No board modification is required for ongoing development.

## 0.9.16 · Atari application update

[SDK coverage, downloads and installation](sdk/Applications.md). With the corrected DESK installed, only RMTMIDI and VGA8DIAG need replacing. RMTMIDI plays the visible tracker page over DIN. VGA8DIAG now checks the 0.9.16 firmware ID.

## 0.9.16 · Shared MIDI editing

[Firmware update](firmware/0.9.16/README.md) · [Sequencer and drum workflow](sdk/MIDITrack.md). MIDITRAK works with any MIDI receiver on DIN OUT 1. Use MIDIBEAT for RD-6 hits. Studio editors preserve separate format 1 tracks and keep unsupported drum data in saved copies. The desktop also needs the corrected DESK.COM linked above. Earlier firmware lacks these changes.

## 0.9.15 · MIDITrack development branch

Run **MIDITRAK** or use **DESK → Studio → MIDITRAK**. [Update files](firmware/0.9.15/README.md) · [Controls and limits](sdk/MIDITrack.md). Use matching firmware and clients from the same build. The archive below predates MIDITrack.

## 0.9.14 · VGA desktop preview

Run **DESK** from BW-DOS. Select one of five tabs, click an application and choose Open. You can still run each COM directly. [Application controls and installation](sdk/Applications.md) · [GUI development](sdk/VGA-GUI.md) · [Archived releases](firmware/)

**[Archived firmware and withdrawal notice](firmware/0.9.14/README.md)**

MIDIBEAT uses eight RD-6 lanes on channel 10. It retains General MIDI backing on channels 1–9 and 11–16 during playback and saving. Existing 0.9.13 desktop users need only the firmware update.

![DESK application launcher](firmware/0.9.14/DESK.png)

### Developing a new application

Start with [the SDK](sdk/README.md) and [project conventions](AGENTS.md). Follow MIDIBEAT for controls, USB mouse handling and SD file selection. Register stable IDs in [apps.def](sdk/apps.def). Use PD1 for the Atari display and keyboard, keeping MIDI scheduling and rendering on the Pico. The OPTION panel supports existing keyboard applications during migration.

Keep a backup of your working card. The update package needs an existing A/B installation showing PICOUPD READY. A factory disk replaces all four virtual drives.

## Before connecting the Atari

With all power removed, set **IN RX 05, OUT 1 TX 04, OUT 2 TX 08**. Leave the J16 override open and external power inputs disconnected for USB power. The default MIDI selectors conflict with SIO. Power the Pico and buffer first. Turn off the Atari first.

[Printable wiring sheets](docs/Bench-wiring.pdf) · [Midimuso manual](docs/picoMIDI_manual-2.pdf) · [SIO](docs/SIO.md) · [VGA header](docs/VGA.md)

| Interface | Pico assignment |
|---|---|
| SIO | GP0 TX, GP1 RX, GP2 COMMAND at 19,200 baud |
| MIDI | GP4 TX and GP5 RX at 31,250 baud. GP8 optional THRU |
| VGA | GP10 red, GP11 green, GP12 blue, GP14 VS, GP15 HS |
| SPI0 SD | GP16 MISO, GP17 CS, GP18 SCK, GP19 MOSI |

The 0.9.4 wiring sheets still apply. Expect the new firmware banner to show 0.9.15. The [setup guide](docs/Build-guide.md) includes module voltage checks and the power sequence.

## Use the system

- **MUSIC** — [VGAGM](docs/VGAGM.md) uses the VGA browser with Tab. C selects the [SC-55](docs/SC55.md), T tests DIN and A opens the [profile rack](docs/Profile-rack.md). [VGAMULTI](docs/VGAMULTI.md) retains the classic VGA browser and Atari meters. Use VGAGM on a solo SC-55 because VGAMULTI can disable parts 1 and 10. [Instrument profiles](profiles) · [DIN troubleshooting](docs/DIN-test.md)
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
