# picoMIDI · Atari XE and XEGS

[Setup and schematics](docs/Build-guide.md) · [Disk and terminal guide](docs/Distribution.md) · [Atari BASIC and ca65 SDK](sdk/README.md) · [Earlier 0.9.6 build results](https://github.com/royedmund/picoMIDI/actions/runs/52266516244)

The Atari runs BW-DOS, accepts keyboard input and displays local graphics. A Pico 2 W serves four drives over SIO, plays SD files over Midimuso DIN, handles Wi-Fi terminals and drives an independent 640 × 480 eight-colour VGA display.

## 0.9.9 development build · Atari instrument panel

[Installation and checksums](firmware/0.9.9/README.md) · [VGAGMFIX.COM](firmware/0.9.9/Atari/VGAGMFIX.COM) · [A/B update](firmware/0.9.9/UPDATE/ATARISIO.UPD) · [Standalone UF2](firmware/0.9.9/BOOTSEL/picoMIDI-0.9.9-pico2w.uf2)

The Atari shows the active profile, all 16 channel routes, instruments, mute state and activity while VGA retains Player and Files. The two displays have been observed together during playback on real hardware. [Player controls](docs/VGAGM.md)

**All new applications must use the [shared SDK](sdk/README.md)** for Atari–Pico communication and [PD1](sdk/Display.md) for Pico-driven Atari panels. Existing clients retain their original protocols.

## Previous 0.9.8 Wi-Fi update and VGAGM

[Setup guide](firmware/0.9.8/README.txt) · [Complete kit](firmware/0.9.8/picoMIDI-WiFi-Setup-098.zip) · [Checksums](firmware/0.9.8/SHA256SUMS.txt)

**Keep the existing FAT32 card and PICOHD.IMG.** A/B slots live on the Pico 2 W's internal flash. Back up your data before changing the layout. Read the PICOUPD line on the VGA startup screen first.

| Startup screen | Next step |
|---|---|
| 0.9.7 with PICOUPD READY | Skip USB setup and stage the [0.9.8 trial package](firmware/0.9.8/UPDATE/ATARISIO.UPD). |
| Ordinary 0.9.6 or 0.9.7 showing OFF / outside A or B | Follow the [one-time procedure](firmware/0.9.8/README.txt). The [partition table](firmware/0.9.8/BOOTSEL/1-TABLE.UF2) changes flash layout. Re-enter BOOTSEL before copying the [0.9.7 starter firmware](firmware/0.9.8/BOOTSEL/2-PICO97.UF2). |
| 0.9.8 already installed | Use a newer trial package only when PICOUPD is READY. |
| Other errors or custom layout | Stop and check the exact slot status before writing anything. |

On a trusted private LAN, start WIFISYNC on the Atari and wait for READY. Use the Wi-Fi File Manager's SD UPDATE destination or run the following from the repository root with Python 3.9 or later.

```powershell
python .\firmware\0.9.8\Windows\stage.py
```

After upload succeeds, press SELECT to close sharing. Run PICOUPD on the Atari, check the proposed version and confirm locally. Keep power connected throughout installation. The 0.9.8 firmware adds a slot status query, creation of missing UPDATE folders on authorised uploads and a CRC check of the closed staging file before replacement. For the first transfer from 0.9.7 create UPDATE manually.

**[VGAGM.COM](firmware/0.9.8/Atari/VGAGM.COM)** goes in D2:>MUSIC. With 0.9.7 or 0.9.8 the Atari shows 16 channel meters. Tab switches VGA between Player and Files. Return opens or plays. Space selects for routing without starting playback. The client falls back to the original Atari browser on 0.9.6. [Controls and design](docs/VGAGM.md)

The kit contains the 0.9.7 starter and the 0.9.8 trial. The [kit](firmware/0.9.8/) includes the same Atari maintenance utilities as the 0.9.6 disk. Host tests and simulated transfers passed. Physical installation, update and rollback still need bench testing.

## Previous matched 0.9.6 release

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

- **MUSIC** — [VGAGM](docs/VGAGM.md) uses the VGA browser in development builds. In 0.9.6 the browser runs on Atari. C selects the [SC-55](docs/SC55.md), T tests DIN and A opens the [profile rack](docs/Profile-rack.md). [VGAMULTI](docs/VGAMULTI.md) retains the classic VGA browser and Atari meters. Use VGAGM on a solo SC-55 because VGAMULTI can disable parts 1 and 10. [Instrument profiles](profiles) · [DIN troubleshooting](docs/DIN-test.md)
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
