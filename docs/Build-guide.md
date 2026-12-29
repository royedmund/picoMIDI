# Hardware setup and build guide

For the 0.9.14 GUI preview follow [these update instructions](../sdk/Applications.md). The historical 0.9.5 files below are for reference only. Do not install them over an A/B setup.

[Print all four wiring sheets](Bench-wiring.pdf) · [Matched downloads](../firmware/0.9.5) · [Midimuso circuit, page 11](picoMIDI_manual-2.pdf#page=11)

The Atari runs BW-DOS and the applications. The Pico 2 W serves four disk partitions over SIO, reads MIDI files directly from the card, drives an independent VGA screen and sends DIN MIDI. Keep the Atari monitor connected. Audio comes from the instrument.

## Parts and orientation

- Raspberry Pi Pico **2 W** with accessible headers, Midimuso picoMIDI carrier, three selector shunts, USB data cable and adequate regulated USB power.
- Waveshare VGA PS2 Board, VGA cable, 640 × 480 monitor and six wires.
- Catalex microSD adapter, FAT32 microSD card and six short SPI/power leads.
- Numbered Atari 13-contact SIO plug or verified cable, breadboard, jumpers, one 74HCT244N DIP-20, two 1 kΩ resistors, one 4.7 kΩ resistor and one 100 nF ceramic capacitor.
- Atari XE or XEGS with keyboard and display, DIN MIDI cable, instrument such as the SC-55 and headphones or amplified speakers. Add a second MIDI cable for input or identity requests.

Disconnect all power for assembly. View the Pico component side up with USB at the top. Physical pin 1 is top left, 20 bottom left, 21 bottom right and 40 top right. Align the Pico with the carrier outline and check pin 1 before seating it. Use labelled breakouts or stacking headers. Check continuity to each physical pin, including across split power rails. GP numbers differ from physical pins. Use a common ground for the carrier, adapter, VGA, buffer and SIO.

## 1. Midimuso DIN and power

![Carrier connections and power](Wiring-1.png)

Remove the factory selector links. Fit just one shunt per function on the printed pair for the indicated GPIO. See [manual page 3](picoMIDI_manual-2.pdf#page=3).

| Selector | Set to | Pico physical | Cable |
|---|---|---|---|
| IN | RX 05 | 7 | From instrument OUT |
| OUT 1 | TX 04 | 6 | To instrument IN |
| OUT 2 | TX 08 | 11 | Leave unused initially |

Keep GP0 and GP1 free for SIO and GP12 for blue. Leave J16 (USB power override) open. Leave the 12 V barrel and Eurorack inputs disconnected. Use USB power only in this build. VBUS pin 40 supplies local 5 V and 3V3 OUT pin 36 supplies the reset pull-up. Never join these rails. The carrier includes its own DIN interface. Do not wire GPIO directly to DIN. THRU starts off. Use D2:>MUSIC>DINLINK.COM to enable forwarding from IN to OUT 2. Avoid a MIDI feedback loop.

## 2. VGA

![RGB111 and separate sync signals](Wiring-2.png)

Use [the header table](VGA.md) on the [Waveshare board](https://www.waveshare.com/wiki/VGA_PS2_Board). GP10/11/12 go to R2/G2/B2. GP14 is vertical, GP15 horizontal. Use the onboard resistors. Connect ground and leave the board power, PS/2 and remaining colour inputs open. Select VGA on the monitor.

## 3. SD and files

![SPI0 connector in silkscreen order](Wiring-3.png)

Check the actual adapter before connecting VCC. The drawing assumes a verified 5 V input module with onboard 3.3 V regulation and compatible logic levels. Confirm MISO is 3.3 V logic. A 3.3 V-only breakout uses pin 36 within its supply budget. If uncertain, leave VCC disconnected until identified. SPI0 uses GP16 MISO, GP17 CS, GP18 SCK and GP19 MOSI.

1. Back up the entire card. For a fresh FAT32 card extract [PICOHD.zip](../firmware/0.9.5/PICOHD.zip). Put **PICOHD.IMG** (67,107,216 bytes) at the root. Replacing this file replaces D1 SYSTEM, D2 DEV, D3 MUSIC and D4 WORK.
2. For an existing installation use a spare card and follow the [migration notes](Distribution.md). Reusing an older image leaves the old clients in place.
3. Put a known working .MID file in /MIDI on the physical card, separate from D3. Keep /PROFILES writable and preserve existing settings. /UPDATE/ATARISIO.UPD is only for the optional updater. Eject the card cleanly and insert with power off.

## 4. Atari SIO

![SIO transmitter and receiver circuit](Wiring-4.png)

Count U1 pins counterclockwise from the upper left with the notch up. Use the [full U1 table, input protection alternatives and references](SIO.md). Confirm the plug orientation by continuity. The solder side reverses the mating view. Use only SIO contacts 3, 5, 6 and 7. Leave 10 and 12 disconnected.

- GP0 controls U1 pin 1. Ground pin 2 so pin 18 pulls SIO 3 low or releases it. Fit the recommended 4.7 kΩ pull-up at pin 1. Keep the 100 nF bypass close to pins 20 and 10. Remove temporary bench pull-ups on SIO 3 and 5.
- SIO 5 goes through 1 kΩ to GP1 and SIO 7 through a separate 1 kΩ to GP2. SIO 6 goes to GND. These resistors limit current only. This arrangement relies on powered RP2350 fault-tolerant inputs at 3.3 V I/O. Do not substitute an RP2040 or allow the Atari to drive an unpowered Pico. If independent power loss is possible, review the protected receiver option first.
- Power the Pico and buffer together before the Atari. Turn the Atari off first. Never hot-plug SIO.

## First boot and playback

1. Leave SIO disconnected. Check rails for shorts before applying power. Hold BOOTSEL while connecting Pico USB to the PC. Release it when the RP2350 drive appears. Copy [atari_sio_updater.uf2](../firmware/0.9.5/atari_sio_updater.uf2) to that drive. The standalone MIDI test replaces the player if flashed. For an existing A/B installation follow [PICOUPD](../firmware/0.9.5/PICOUPD.md) instead. Skip flashing if already on 0.9.5.
2. Check VGA for 0.9.5, colour strip and SD mounted. Power down. Connect SIO with no competing D1 device and connect OUT 1 to SC-55 IN. Start the instrument at low volume, then the Pico. Once storage is ready hold OPTION while switching on the Atari. Expect a rising VALID FRAMES count and a BW-DOS prompt. The VGA diagnostics remain until a VGA client takes over.
3. Run `D2:>MUSIC>VGAGM.COM`. Press **C** to select the [SC-55](SC55.md), **T** to test notes, then select a file and press Return. Tab toggles files and meters. X stops. W saves channel changes. First selection creates /PROFILES/SC55/SC55.CFG if absent. Back up the whole profile directory.
4. For a shared rack use [VGAMULTI](VGAMULTI.md) with VGA navigation and Atari meters. It can disable SC-55 parts 1 and 10 for other modules. Use VGAGM for a solo SC-55. [GAIA tests](DIN-test.md) remain separate.

| Symptom | Check first |
|---|---|
| No VGA or missing blue | Monitor input, HS/VS order, B2 and GP12 selector conflicts |
| SD mounted but no DOS | Extracted filename and length, D1 conflict, OPTION and SIO return path |
| Zero frames after boot attempt | RX 05 and TX 04 selectors, common ground, COMMAND and DATA OUT. A D1 read appears as 31 / 52 hex |
| Frames rise but no response | U1 enable, grounded pin 2, output 18 to SIO 3 and image availability |
| Silent instrument | OUT 1 cable direction, module audio, channel and mute settings. DIN ready alone cannot detect sound |
| PICOUPD error 03 or 05 | Exit. Check for an equal/older version or unavailable inactive slot respectively |

Earlier bench tests established VGA colour bars, BW-DOS boot and SC-55 playback. The complete 0.9.5 combination still needs a hardware pass.

## Windows and local rebuild

With Git for Windows and an unused destination, clone once in PowerShell.

```powershell
git -c core.autocrlf=false clone --branch main https://github.com/royedmund/picoMIDI.git 'D:\Downloads\picoMIDI'
```

For an existing checkout use [the main update steps](../firmware/0.9.5/PICOUPD.md). For a fresh Ubuntu 24.04 WSL2 environment with D: mounted at /mnt/d, run the following once in PowerShell. Keep an existing working toolchain.

```powershell
wsl.exe -u root -- bash -c 'apt-get update && apt-get install -y build-essential gcc-arm-none-eabi libnewlib-arm-none-eabi libstdc++-arm-none-eabi-newlib cmake ninja-build python3 python3-venv python3-pip nodejs git ca-certificates libusb-1.0-0-dev pkg-config cc65'
wsl.exe --exec bash -c 'python3 -m venv ~/xegs-venv && ~/xegs-venv/bin/python3 -m pip install py65==1.2.0'
```

Run from the checkout. Network access is required for pinned platform sources and dependencies. Check the tests and build exit status before copying any files.

```powershell
Set-Location -LiteralPath 'D:\Downloads\picoMIDI' -ErrorAction Stop
wsl.exe --exec bash tests/run.sh
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\Build-PicoMIDI.ps1
```

Look under D:\Downloads\picoMIDI-builds for timestamped release directories. Top-level CMake builds only the standalone MIDI test. To regenerate the drawings on Ubuntu install python3-reportlab, fonts-dejavu-core and poppler-utils. Run `python3 tools/draw_wiring.py` then `pdftoppm -scale-to 1300 -png docs/Bench-wiring.pdf docs/Wiring` from the project root.
