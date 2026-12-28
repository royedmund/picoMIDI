# picoMIDI • Atari XE / XEGS
**0.9.3 SC-55 bench build** · [Setup and controls](docs/SC55.md) · [USB firmware](firmware/0.9.3/atari_sio_updater.uf2) · [Profile](profiles/SC55.CFG)

Press C while stopped in VGAGM or VGAMULTI to select the Sound Canvas. Keep the 0.9.2 launchers and disk.

**0.9.2 bench build** · [BOOTSEL UF2](firmware/0.9.2/atari_sio_updater.uf2) · [Atari controls](docs/VGAGM.md) · [VGAMULTI guide](docs/VGAMULTI.md) · [DIN test](docs/DIN-test.md)

On 0.9.0 keep the current disk image. After installing the UF2 run VGAGM and press A once idle to enter VGAMULTI. Tab switches between browser and visualiser. For direct launch replace the older VGAMULTI.COM in D2:>MUSIC with [this client](firmware/0.9.2/VGAMULTI.COM). [Clean image for a spare card](firmware/0.9.2/PICOHD.zip) replaces all four drives.

![Atari views rendered with simulated data](docs/Atari-views.png)

**0.9.0 experimental • VGAGM** · [GAIA setup and controls](docs/VGAGM.md) · [0.8.5 milestone](https://github.com/royedmund/picoMIDI/tree/milestone/0.8.5)

[First test kit](firmware/0.9.0/GAIA090.zip) · [BOOTSEL UF2](firmware/0.9.0/atari_sio_updater.uf2) · [Atari client](firmware/0.9.0/VGAGM.COM) · [Clean image](firmware/0.9.0/PICOHD.zip) · [A/B package](firmware/0.9.0/ATARISIO.UPD)

VGAGM adds independent VGA monitoring, identity polling, SD configuration, user channel assignments and GM fallback. Use the matching firmware and D2:>MUSIC>VGAGM.COM. The fresh image replaces all drives. See the setup guide before copying anything.

## Previous release and original PICOMIDI controls
**0.8.5 experimental** · BW-DOS 1.5 · Raspberry Pi Pico 2 W · Midimuso picoMIDI

The Atari is the primary display for BW-DOS, keyboard input and Atari graphics. VGA is an independent secondary display. The Pico reads Standard MIDI Files
from SD, schedules events and drives DIN MIDI. No USB MIDI adapter is required.
The portable [routing engine](player/engine.c) and [instrument profiles](profiles)
are independent of the Atari SIO and VGA code.

[Board manual](docs/picoMIDI_manual-2.pdf) · [Builds](https://github.com/royedmund/picoMIDI/actions/workflows/din.yml) · [Adding instruments](docs/profiles.md)

[SIO bench log · 28 December 2026](docs/SIO-bench-2026-12-28.md)

## Upgrading a working 0.8.4 system

Keep the current PICOHD.IMG. Back up the SD card first. With the system powered off, replace only `UPDATE/ATARISIO.UPD` on the physical SD card with [the 0.8.5 package](firmware/0.8.5/ATARISIO.UPD). Run PICOUPD on the Atari. The 0.3 client can perform this check. Verify installed 0.8.4 and candidate 0.8.5 before confirming. Leave both machines powered throughout any write and restart.

If preflight reports **05 / NO FLASH**, exit. The current firmware could not validate a safe inactive target. Use the [BOOTSEL UF2](firmware/0.8.5/atari_sio_updater.uf2) with external power disconnected to run the diagnostics. Do not erase or repartition the board. The UF2 does not provision A/B slots. If a write has already started and fails, record the status and stop.

### Reading the VGA screen

- FLASH identifies the ROM boot partition. An unconfirmed slot means the firmware cannot identify A or B.
- PICOUPD READY shows which inactive slot passed the boot-time target checks. Package validation and the write-time checks still apply.
- OFF identifies a missing A/B pair, a boot check failure, an unavailable target or a boot outside the expected slots. Photograph both lines for diagnosis.

### Atari utility

Copy [PICOUPD.COM 0.4](firmware/0.8.5/PICOUPD.COM) to `D2:>TOOLS>PICOUPD.COM` with your image file manager on a backup copy, or use the fresh image below. The utility adds explanations below the status message while retaining SIO, state and error codes. Error 03 means the version is equal or older. It occurs before partition validation. Installing firmware alone leaves the Atari utility unchanged.

## Fresh installation

[Disk image](firmware/0.8.5/PICOHD.zip) · [Pico 2 W BOOTSEL firmware](firmware/0.8.5/atari_sio_updater.uf2) · [Checksums](firmware/0.8.5/SHA256SUMS.txt)

1. Back up the entire SD card. Replacing PICOHD.IMG resets **all four drives**.
2. With power off, put the extracted PICOHD.IMG in the SD root. Preserve your other SD files. An older image can still run the removed command.
3. With the Atari off and the Pico disconnected from the circuit supplies, use USB BOOTSEL to install the UF2. Use only one update method.
4. Start the Pico first. Check VGA for version 0.8.5 and SD mounted. Cold boot the Atari with OPTION held. Check the BW-DOS prompt and try `DIR D1:` and `DIR D2:`. VGA should continue counting valid frames.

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
   The Atari shows the player controls. A full refresh takes about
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
The FAT /MIDI directory is separate from D3. The build adds two programs.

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
Legacy utilities remain on the image. USB-specific controller features and
old automatic SysEx setup in legacy players are outside the new profile system.
Full DIN hardware verification is pending. Check SIO, SD, VGA, Wi-Fi and MIDI individually
before relying on this build.

Further reading supplied for the project includes [MIDICar](https://github.com/GSoftwareDevelopment/MIDICar-Player),
[UMass 6502 MIDI controller](https://www.umassamherstm5.org/blog/my-circuits-and-code-project-a-6502-based-midi-controller),
[6502.org](https://6502.org/forum/viewtopic.php?t=5415&start=45),
[Modern 6502](https://www.mikekohn.net/micro/modern_6502.php) and
[BeebMIDI](https://www.muzines.co.uk/articles/beebmidi/7896).

## VGA boot diagnostics · 0.8.5 experimental · 28 December 2026

[BOOTSEL UF2](firmware/0.8.5/atari_sio_updater.uf2) · [Trial update](firmware/0.8.5/ATARISIO.UPD) · [SIO connections](docs/SIO.md) · [VGA connections](docs/VGA.md)

The screen uses the WaveBars palette and wiring with the DIN firmware's DMA video driver. VALID FRAMES counts checksum-valid SIO commands in hexadecimal. The last device and command start as dashes. Disk traffic alone leaves this screen active. There is no timer. Only a dedicated VGA request takes over.

Integrated hardware testing of 0.8.5 is pending.

The DIN VGA8 firmware starts the monitor before mounting the SD card. It shows
the firmware version, release date, experimental status and storage result
even without the Atari connected. The version comes from the same build
settings as the firmware updater. The SD status reports the mount result
only. It does not verify the contents of all four drives.

### Cardless VGA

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
check. The VGA wiring remains unchanged.
