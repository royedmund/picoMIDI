# Atari 8-bit SIO · Pico 2 W

For Atari XL/XE/XEGS **13-pin SIO** only. Stop if the computer is an Altair, an RS-232 port or any other interface. Identify the numbered contacts with the cable disconnected. Plug and solder views are mirror images. Names below use the Atari's perspective.

The DIN firmware uses UART0 at 19,200 baud, 8N1, with active-low COMMAND on GP2. Keep [VGA](VGA.md) unchanged. On the Midimuso carrier, move **MIDI OUT 1 to GP4, MIDI IN to GP5 and MIDI OUT 2 to GP8** with all power off before connecting SIO. The factory GP0 and GP1 selections conflict with SIO. No MIDI cable is needed for that conflict.

## One-chip wiring proposal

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

## If retaining a previous 74HCT244N output stage

This is an alternative for the **GP0 outbound path only**. Do not connect two drivers to this path. A 5 V HCT244 cannot provide 3.3 V receive levels on its own. If building from scratch, use the one-chip wiring above.

| 74HCT244N DIP pin | Connection |
|---|---|
| 20, 10 | Regulated local +5 V and common ground respectively. Bypass with 100 nF at the IC |
| 1, /1OE | GP0 plus 4.7 kΩ to Pico 3V3 |
| 2, 1A1 | GND |
| 18, 1Y1 | SIO 3 DATA IN |
| 19, /2OE | Local +5 V |
| 4, 6, 8, 11, 13, 15, 17 | GND |
| 3, 5, 7, 9, 12, 14, 16 | Open |

Keep the buffer and Pico powered together and establish idle high before powering the Atari. Power off the Atari first. The HCT stage lacks the LVC part's partial-power-down guarantee. Retain separate protected receive channels for SIO 5 and 7.

## First test without an SD card

1. Flash the DIN boot UF2 using BOOTSEL. The firmware screen should show the version, colour strip, storage result and zero valid frames.
2. Disconnect power before wiring. For a receive-only test connect ground, SIO 5 and SIO 7 through the buffer. Leave SIO 3 disconnected. Power the Pico first, then boot the Atari with no other disk emulator attached.
3. Watch VALID FRAMES. It increments on each five-byte SIO command with a valid checksum. The last device and command are hexadecimal. A D1 read is 31 / 52. Repeated attempts and boot failure are expected without a return line or disk. This proves reception only.
4. Power down. Add SIO 3 through the open-drain stage and install the prepared SD card with PICOHD.IMG. Booting BW-DOS tests replies. MIRROR.COM can take over automatically when it sends its first valid row.

## References

- [Atari SIO connector and protocol](https://www.atarimax.com/jindroush.atari.org/asio.html)
- [TI SN74LVC07A pinout and electrical limits](https://www.ti.com/lit/ds/symlink/sn74lvc07a.pdf)
- [TI SN74HCT244](https://www.ti.com/lit/ds/symlink/sn74hct244.pdf)
- [Original Atari project interface](https://github.com/royedmund/Atari-XE-XEGS-BW-DOS/blob/3823e6216a59716bbddf589b93293d6daec8c1fd/PICO/docs/hardware-wiring.md)
- [Midimuso manual, page 3](picoMIDI_manual-2.pdf)
