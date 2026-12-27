# picoMIDI • Atari XE / XEGS
**0.8.3 experimental** · BW-DOS 1.5 · Raspberry Pi Pico 2 W · Midimuso picoMIDI

The 6502 runs the keyboard and display client. The Pico reads Standard MIDI Files
from SD, schedules events and drives DIN MIDI. No USB MIDI adapter is required.
The portable [routing engine](player/engine.c) and [instrument profiles](profiles)
are independent of the Atari SIO and VGA code.

[Board manual](docs/picoMIDI_manual-2.pdf) · [Builds](https://github.com/royedmund/picoMIDI/actions/workflows/din.yml) · [Adding instruments](docs/profiles.md)

[SIO bench log · 28 December 2026](docs/SIO-bench-2026-12-28.md)

## Before connecting the Atari

**Move all three MIDI jumpers with power disconnected.** The factory positions
overlap SIO. See page 3 of the board manual. These settings apply to the DIN
firmware only. The [standalone factory-jumper test](docs/OUT1-test.md) and its
old UF2 cannot run this system.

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

## First run

1. Download **picoMIDI-DIN** from a passing build. Use a spare card or a complete
   backup. The fresh PICOHD.IMG replaces all four partitions. Keep existing
   data separate. Extract SD-Extras.zip at the card root, add your own files
   to /MIDI and keep WIFI.CFG private.
2. The build produces VGA8/atari_sio_updater.uf2 and VGA8/ATARISIO.UPD for
   the inherited Pico 2 W A/B setup. The UPD is for an existing compatible
   updater. The OUT 1 test alone has no updater. Confirm the board mapping
   before powering it up. Do not connect the Atari with the factory jumpers.
3. Connect OUT 1 to one instrument's IN and its OUT to picoMIDI IN. Boot
   BW-DOS and run **PICOMIDI**. Press **S** and then **V** twice to see the
   device list. With no reply, select the profile with **N** and press **M**.
4. Press **B** to browse up to 64 root /MIDI entries, **P** to play or **X**
   to stop. For a controller, press **L** to route incoming channel messages.
   Use **T** for hardware-assisted THRU and **Esc** to stop and leave.
   VGA shows the same player rows as the Atari. A full refresh takes about
   a second over SIO.

| Key | Function |
|---|---|
| V | Cycle through 16 routes, selected device details and device list |
| N / M | Next profile / enable or disable manually |
| S / K | Scan / acknowledge an unknown identity |
| A / Y | Select an action / explicitly transmit it |
| B / P / X | Next file / play / stop |
| L / T | Live input routing / switch OUT 2 THRU |

### Disk and display

D1 SYSTEM stays read-only during normal service. D2 DEV retains TOOLS,
MUSIC and COMMS. D3 MUSIC and D4 WORK retain their original geometry.
The FAT /MIDI directory is separate from D3. The build adds three programs.

| Application | Purpose |
|---|---|
| D2:>MUSIC>PICOMIDI.COM | Scan, profiles, live routing and SD playback |
| D2:>TOOLS>MIRROR.COM | STARTUP.BAT installs a RAM E: input hook |
| D2:>COMMS>DINLINK.COM | Toggle OUT 2 THRU and report its state |

MIRROR hooks the editor when BW-DOS requests input. It compares 24 rows
of 40 screen codes, sending changes and periodic full refreshes. This is a
prompt snapshot. Typing, direct screen writes and running programs may stay
invisible until the next E: read. Graphics modes are skipped. Inverse text
is retained and Atari graphic symbols approximated. Native VGA has priority.
The hook reserves memory through $29FF if MEMLO is below $2800. Programs
that load over $2800–$29FF are incompatible while the hook is resident.
Cold boot without MIRROR in STARTUP.BAT to disable it. The DOS binary is
unchanged. The Wi-Fi service and MIDI player use the existing exclusive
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
Legacy utilities remain on the image. USB-specific controller features and
old automatic SysEx setup in legacy players are outside the new profile system.
Full DIN hardware verification is pending. Check SIO, SD, VGA, Wi-Fi and MIDI individually
before relying on this build.

Further reading supplied for the project includes [MIDICar](https://github.com/GSoftwareDevelopment/MIDICar-Player),
[UMass 6502 MIDI controller](https://www.umassamherstm5.org/blog/my-circuits-and-code-project-a-6502-based-midi-controller),
[6502.org](https://6502.org/forum/viewtopic.php?t=5415&start=45),
[Modern 6502](https://www.mikekohn.net/micro/modern_6502.php) and
[BeebMIDI](https://www.muzines.co.uk/articles/beebmidi/7896).

## VGA boot diagnostics · 0.8.3 experimental · 27 December 2026

[BOOTSEL UF2](firmware/0.8.3/atari_sio_updater.uf2) · [Trial update](firmware/0.8.3/ATARISIO.UPD) · [SIO connections](docs/SIO.md) · [VGA connections](docs/VGA.md)

![Simulated cardless boot screen with one sample SIO read](firmware/0.8.3/preview.png)

The screen uses the WaveBars palette and wiring with the DIN firmware's DMA video driver. VALID FRAMES counts checksum-valid SIO commands in hexadecimal. The last device and command start as dashes. Disk traffic alone leaves this screen active. There is no timer. The first accepted mirror row, player display request or native VGA session takes over. The standard BW-DOS startup runs MIRROR.COM, so that first request can be automatic.

Host tests and firmware build passed. Integrated hardware testing is pending. The picture above is a software rendering.

The DIN VGA8 firmware starts the monitor before mounting the SD card. It shows
the firmware version, release date, experimental status and storage result
even without the Atari connected. The version comes from the same build
settings as the firmware updater. The SD status reports the mount result
only. It does not verify the contents of all four drives.

The release screen remains until the first text mirror or VGA application.
Use the existing 0.8.0 SD card and wiring. No disk replacement is needed.

## Cardless VGA · 0.8.2 · 26 December 2026

Power up with just the VGA monitor connected. The release screen is drawn
before MIDI and SD initialisation. With no card response it stays on screen
until a display client takes over. The six-wire SPI connector has no card
detect switch, so the same warning can indicate a wiring or read failure.
Power off before fitting the card and restart to mount it. BW-DOS and SD
playback still need the card.

For direct USB BOOTSEL installation use the non-trial atari_sio_updater.uf2.
ATARISIO.UPD remains a trial build for a provisioned A/B updater. With VGA
running, a not-ready or disk I/O error at FAT mount no longer prevents trial
confirmation. A readable card with an invalid boot image still fails the disk
check. The existing 0.8.0 PICOHD.IMG and VGA wiring remain unchanged.
