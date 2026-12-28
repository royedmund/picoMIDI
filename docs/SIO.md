# Atari 8-bit SIO · Pico 2 W

For Atari XL/XE/XEGS **13-pin SIO** only. Stop if the computer is an Altair, an RS-232 port or any other interface. Identify the numbered contacts with the cable disconnected. Plug and solder views are mirror images. Names below use the Atari's perspective.

The DIN firmware uses UART0 at 19,200 baud, 8N1, with active-low COMMAND on GP2. Keep [VGA](VGA.md) unchanged. On the Midimuso carrier, move **MIDI OUT 1 to GP4, MIDI IN to GP5 and MIDI OUT 2 to GP8** with all power off before connecting SIO. The factory GP0 and GP1 selections conflict with SIO. No MIDI cable is needed for that conflict.

[28 December bench log](SIO-bench-2026-12-28.md) covers the actual 1 kΩ wiring during early testing.

## One-chip bench circuit for the Pico 2 W

[Printable sheet 4](Bench-wiring.pdf#page=4) · [Complete build](Build-guide.md)

![One 74HCT244N, reset pull-up and two 1 kΩ receive resistors](Wiring-4.png)

Use the U1 table below. Connect SIO 6 to Pico ground (3). Fit **1 kΩ** from SIO 5 to GP1 and **1 kΩ** from SIO 7 to GP2. No divider legs. Keep GP1 and GP2 as inputs. Omit U2. Fit the recommended 4.7 kΩ from U1 pin 1 to 3V3 to hold the transmitter released during reset. Remove temporary test pull-ups on SIO 3 and 5 before connecting the Atari. The [early 1.5 kΩ sheet](SIO-1K5.pdf) is historical.

**Power order matters.** The two series resistors limit current and do not shift the logic level. This relies on the [RP2350 powered fault-tolerant inputs](https://datasheets.raspberrypi.com/rp2350/rp2350-datasheet.pdf) with 3.3 V I/O power and nominal 5 V SIO signals. Do not use with an RP2040. Wire with both systems off. Power the Pico and local buffer together first, then power the Atari. Turn off the Atari before removing USB or buffer power. If power can drop independently, use the protected receive option below.

For the receive-only test, follow the first-test section using R2 and R3 instead of the receive buffer. Leave U1 pin 18 disconnected from SIO 3 until ready for replies.

## Protected receive option using the 74HCT244N and U2

![Pico to Atari SIO wiring](SIO-HCT244.png)

[Full-size vector diagram](SIO-HCT244.svg). This is a proposed interface, pending bench verification. IC numbers are package pins. Pico numbers in parentheses are physical pins.

U1 drives DATA IN low or releases it to the Atari pull-up. GP0 drives the active-low enable. The 4.7 kΩ resistor goes from GP0 to 3V3, outside the signal path. U1 pin 2 must stay grounded.

| 74HCT244N DIP pin | Connection |
|---|---|
| 20, 10 | Regulated local +5 V and common ground respectively. Bypass with 100 nF at the IC |
| 1, /1OE | GP0 plus 4.7 kΩ to Pico 3V3 |
| 2, 1A1 | GND |
| 18, 1Y1 | SIO 3 DATA IN |
| 19, /2OE | Local +5 V |
| 4, 6, 8, 11, 13, 15, 17 | GND |
| 3, 5, 7, 9, 12, 14, 16 | Open |

Keep the buffer and Pico powered together and establish idle high before powering the Atari. Power off the Atari first. The HCT stage lacks the LVC part's partial-power-down guarantee. For the protected variant only, replace R2 and R3 with the channels below.

### Receive protection

The proposed U2 is a non-inverting [SN74LVC2G17DBV](https://www.ti.com/lit/ds/symlink/sn74lvc2g17.pdf) on a labelled SOT-23-6 breakout. If you already have verified 5 V to 3.3 V receive protection, use it in place of U2. Never route 5 V HCT outputs to Pico GPIO.

| Signal | Atari SIO | U2 input | U2 output | Pico |
|---|---|---|---|---|
| DATA OUT | 5 | 1 | 6 | GP1 RX (2) |
| /COMMAND | 7 | 3 | 4 | GP2 (4) |

U2 pin 5 to Pico 3V3 OUT (36), pin 2 to common ground. Fit a 100 nF capacitor across those pins. Connect Pico GND (3) to SIO 4 or 6. Leave SIO power pin 10 disconnected. Avoid floating U2 inputs when testing without the Atari. For standalone VGA testing disconnect U2 from the Pico or hold its disconnected inputs high with temporary test links to 3V3. Remove test links before attaching SIO.

## First test without an SD card

1. Flash the DIN boot UF2 using BOOTSEL. The firmware screen should show the version, colour strip, storage result and zero valid frames.
2. Disconnect power before wiring. For a receive-only test connect ground, SIO 5 and SIO 7 via the selected receive circuit. Leave SIO 3 disconnected. Power the Pico first, then boot the Atari with no other disk emulator attached.
3. Watch VALID FRAMES. It increments on each five-byte SIO command with a valid checksum. The last device and command are hexadecimal. A D1 read is 31 / 52. Repeated attempts and boot failure are expected without a return line or disk. This proves reception only.
4. Power down. Add SIO 3 through the open-drain stage and install the prepared SD card with PICOHD.IMG. Booting BW-DOS tests replies. The Atari should reach the DOS prompt while VGA continues to show diagnostics.

## Alternative one-chip circuit (do not combine with U1 and U2)

![Signal paths and pull-ups](SIO.svg)

Use an **SN74LVC07A** on a labelled 14-pin breakout, powered by the Pico. It has non-inverting open-drain outputs, 5 V tolerant inputs and power-off protection. Use the exact part and confirm the breakout routes each pin directly. Do not substitute a 74HC07 or a 74HCT244 by pin number. This circuit has been checked against the data sheet but awaits bench testing.

| From | IC input | IC output | To | Bias |
|---|---|---|---|---|
| GP0 TX, Pico physical 1 | 1 | 2 | SIO 3 DATA IN | 4.7 kΩ from IC 1 to Pico 3V3 for reset. Atari provides the bus pull-up on SIO 3 |
| SIO 5 DATA OUT | 3 | 4 | GP1 RX, Pico physical 2 | 4.7 kΩ from IC 4 to Pico 3V3 |
| SIO 7 COMMAND | 5 | 6 | GP2, Pico physical 4 | 4.7 kΩ from IC 6 to Pico 3V3 |

- IC 14 to Pico 3V3 OUT (physical 36). IC 7 to Pico GND (physical 3) and SIO 4 or 6. Fit a 100 nF ceramic capacitor directly across IC 14 and 7.
- Ground unused inputs 9, 11, 13. Leave outputs 8, 10, 12 open. When bench testing without a host, hold disconnected inputs 3 and 5 high via removable pull-ups to 3V3. Remove those test pull-ups before attaching the Atari.
- Leave SIO 10 (+5 V) and all other unused SIO pins disconnected. Power the Pico separately. Never connect SIO data lines directly to GPIO or rely on a series resistor alone for translation.
- GP0 low pulls SIO 3 low. GP0 high releases the line for other devices. Do not fit a push-pull transmitter to SIO 3.

## References

- [Atari SIO connector and protocol](https://www.atarimax.com/jindroush.atari.org/asio.html)
- [TI SN74LVC07A pinout and electrical limits](https://www.ti.com/lit/ds/symlink/sn74lvc07a.pdf)
- [TI SN74HCT244](https://www.ti.com/lit/ds/symlink/sn74hct244.pdf)
- [Original Atari project interface](https://github.com/royedmund/Atari-XE-XEGS-BW-DOS/blob/3823e6216a59716bbddf589b93293d6daec8c1fd/PICO/docs/hardware-wiring.md)
- [Midimuso manual, page 3](picoMIDI_manual-2.pdf)
