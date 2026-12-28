# picoMIDI 0.9.4 · DIN release candidate

[Player firmware](firmware/0.9.4/atari_sio_updater.uf2) · [Existing disk update](firmware/0.9.4/D2-DIN.zip) · [Fresh disk](firmware/0.9.4/PICOHD.zip) · [Checksums](firmware/0.9.4/SHA256SUMS.txt) · [Audit](docs/DIN-release.md)

The Atari sends commands over SIO. The Pico 2 W runs MIDI IN and OUT 1 through UART1 at 31,250 baud. OUT 2 is optional THRU. No device enumeration is required. DIN ready means the worker is available. It cannot confirm a connected or audible instrument.

## Update an existing 0.9.3 system

1. Back up the card and work on an offline copy of PICOHD.IMG. Import the contents of D2-DIN.zip into the matching D2 folders with the image manager. Include TOOLS>PICOBUS.COM because the status response changed. Keep /MIDI, /PROFILES and your own data. For a new card use the complete image instead. It replaces all four drives.
2. With external supplies disconnected and J16 open, use BOOTSEL to install the player firmware. The separate midi_out_test.uf2 is only for isolated testing and replaces the player. ATARISIO.UPD is only for provisioned A/B systems.
3. Check 0.9.4 on VGA and boot BW-DOS. Run VGAGM, press C for the [SC-55](docs/SC55.md), then T for test notes. Verify a song, stop it and check MIDI IN with a controller.

## Choose a player

| Program | Displays and routing |
|---|---|
| [VGAMULTI](docs/VGAMULTI.md) | Original VGA browser and Atari meters. Intended for the shared rack. Launch may disable SC-55 parts 1 and 10. |
| [VGAGM](docs/VGAGM.md) | Atari browser with Tab for meters and VGA profile controls. A opens the [profile rack](docs/Profile-rack.md). |
| PICOMIDI | Atari controls and SD profiles |
| DINLINK | Toggle optional THRU |

The Atari is the primary display for BW-DOS, keyboard input and Atari graphics. VGA is an independent secondary display. The Pico reads Standard MIDI Files
from SD, schedules events and drives DIN MIDI.
The portable [routing engine](player/engine.c) and [instrument profiles](profiles)
are independent of the Atari SIO and VGA code.

[Board manual](docs/picoMIDI_manual-2.pdf) · [Builds](https://github.com/royedmund/picoMIDI/actions/workflows/din.yml) · [Adding instruments](docs/profiles.md)

[SIO bench log · 28 December 2026](docs/SIO-bench-2026-12-28.md)

## Before connecting the Atari

**Move all three MIDI jumpers with power disconnected.** The factory positions
overlap SIO. See page 3 of the board manual. These settings apply to the DIN
firmware only. The [standalone test](docs/OUT1-test.md) now uses GP4. The
old factory-jumper UF2 conflicts with SIO.

| Function | GPIO | Details |
|---|---|---|
| SIO | 0 TX, 1 RX, 2 COMMAND | UART0, 19,200 baud, [protected interface and first test](docs/SIO.md) |
| MIDI OUT 1 | 4 | UART1 TX, 31,250 baud |
| MIDI IN | 5 | UART1 RX through onboard optocoupler |
| MIDI OUT 2 | 8 | Optional PIO THRU from IN, off at boot |
| VGA8 | 10, 11, 12, 14, 15 | [Waveshare VGA_R2, VGA_G2, VGA_B2, VGAVS, VGAHS](docs/VGA.md) |
| SD | 16, 17, 18, 19 | SPI0 MISO, CS, SCK, MOSI |

See [SIO wiring](docs/SIO.md), keep the [SD interface](https://github.com/royedmund/Atari-XE-XEGS-BW-DOS/blob/3823e6216a59716bbddf589b93293d6daec8c1fd/PICO/docs/hardware-wiring.md)
and use the [six-wire VGA pinout tested with WaveBars](docs/VGA.md).
Check breakout access and continuity on the assembled board. No direct Atari
5 V signals to Pico GPIO. OUT 2 follows incoming data only when enabled.
Avoid returning THRU to IN.

### Disk and display

D1 SYSTEM stays read-only during normal service. D2 DEV retains TOOLS,
MUSIC and COMMS. D3 MUSIC and D4 WORK retain their original geometry.
The FAT /MIDI directory is separate from D3. Two additional utilities are listed below.

| Application | Purpose |
|---|---|
| D2:>MUSIC>PICOMIDI.COM | Scan, profiles, live routing and SD playback |
| D2:>COMMS>DINLINK.COM | Toggle OUT 2 THRU and report its state |

BW-DOS starts without a resident editor hook. The former $79 screen transfer
command has been removed. PICOMIDI reads its controls over SIO and draws
them on the Atari. Dedicated VGA applications can take over the secondary
display. The Wi-Fi service and MIDI player use the existing exclusive
ownership model. Finish transfers before starting playback.

### Rebuilding

The Windows wrapper runs WSL. Use the [existing WSL prerequisites](https://github.com/royedmund/Atari-XE-XEGS-BW-DOS/blob/3823e6216a59716bbddf589b93293d6daec8c1fd/PICO/docs/build-wsl.md)
including py65 1.2.0 in ~/xegs-venv, plus the cc65 package. Run in PowerShell
from your checkout on D:.

```powershell
git pull --ff-only; if ($LASTEXITCODE -eq 0) { .\Build-PicoMIDI.ps1 }
```

The build uses D:\Downloads\picoMIDI-builds for disposable source and
timestamped image and firmware releases. It downloads a pinned revision of
[the BW-DOS platform](https://github.com/royedmund/Atari-XE-XEGS-BW-DOS/tree/3823e6216a59716bbddf589b93293d6daec8c1fd)
and applies [the integration](tools/overlay.py) to that private copy. This
keeps the original repositories untouched. Top-level CMake still builds the
standalone test. Run `bash tests/run.sh` for portable tests.

### Scope and credits

The DIN player is a new client based on the routing ideas in
[VGAMULTI](https://github.com/royedmund/Atari-XE-XEGS-BW-DOS/tree/3823e6216a59716bbddf589b93293d6daec8c1fd/PICO/experimental/VGA)
and [Atari XE MIDI Player](https://github.com/royedmund/Atari-XE-Midi-Player).
Legacy utilities use the same DIN connection. Their
automatic SysEx setup is outside the new profile system.
Full DIN hardware verification is pending. Check SIO, SD, VGA, Wi-Fi and MIDI individually
before relying on this build.

Further reading supplied for the project includes [MIDICar](https://github.com/GSoftwareDevelopment/MIDICar-Player),
[UMass 6502 MIDI controller](https://www.umassamherstm5.org/blog/my-circuits-and-code-project-a-6502-based-midi-controller),
[6502.org](https://6502.org/forum/viewtopic.php?t=5415&start=45),
[Modern 6502](https://www.mikekohn.net/micro/modern_6502.php) and
[BeebMIDI](https://www.muzines.co.uk/articles/beebmidi/7896).
