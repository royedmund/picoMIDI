# 0.9.16 disk, workload and test guide

[BW-DOS 1.5 Atari memory map](../sdk/Memory-map.md) · [Installation](../sdk/Applications.md) · [Wiring and first boot](Build-guide.md) · [Developer SDK](../sdk/README.md)

## What changed

This is a **factory image**, never an in-place cleanup. Save the entire old card. For an existing setup use a spare FAT32 card and copy your physical MIDI, PROFILES and TUTOR folders and private WIFI.CFG separately. The new image replaces all virtual drives including saved D3 and D4 files. Export personal files first. Keep a matched older image and firmware available for rollback.

D1 SYSTEM is read-only. It contains BW-DOS 1.5, its command processor, DOS utilities, BASIC launcher, manuals and startup. The builder reconstructs the system map from the factory volume, installs the XBW15.DOS boot pointer and verifies every retained file. The optional APT, APETIME, IDEP2TD, RTIME8, S2UTIME, SIDE3TD, ULSD12TD and XFSIO components and their specific manuals are excluded along with the alternate hardware configuration batch file. BW-DOS general help may still mention optional components. Use CLOCK.SYS and TIMESYNC. D3 MUSIC and D4 WORK preserve the factory data layouts. D4 includes TRANSFER.

D2 DEV is formatted from scratch. The [allowlist](../tools/edition.py) produces **51 distinct files**, down from 64. Counts include listings. The included MANIFEST.json records each file's SHA-256. The image remains 67,107,216 bytes to retain the existing geometry. Space is recovered inside the filesystem.

| D2 location | Programs and role |
|---|---|
| MUSIC · 28 | MIDITRAK, MIDIBEAT, MIDIEDIT, MIDILIVE. VGAGM and VGAMULTI for playback. DINLINK, MIDIMON and MIDIDEV for ports and monitoring. PIANO, PIANOTUT, SONGTUT and CHORDTUT for practice. AXIOM, AXREC and AXSTUDIO for a controller. GAIAEDIT, GAIALIB, GAIADUMP, GAIADIAG, GAIAVIEW and GAIASTUD for the SH-01. MIDISYN, MIDIDRUM, MIDISONG, MIDISFX and RMTMIDI for performance. NOTE.LST for a DIN sound check |
| TOOLS · 13 | DESK launcher. WIFISYNC and FTP for transfers, PICOUPD and REBOOT for maintenance, WIFI, IPCONFIG, PING, SDCHECK and PICOBUS for setup and diagnosis. TIMESYNC and DARK are startup dependencies. PROBE.LST is the SDK status example |
| COMMS · 4 | TELNET, TERM80, ANSI80 and VT200 |
| VGA · 6 | VGAGUI mouse lab. VGA8DIAG for the wiring check, BOXES.COM for assembly, PICOLIB.LST for custom BASIC programs, SHAPES.LST and MANDEL.LST for graphics |

The command search order is D1 DOS, D2 TOOLS, MUSIC, COMMS and VGA. Use full paths for BASIC ENTER. WIFITERM duplicated TELNET. Obsolete terminal aliases, overlapping playback front ends, old transfer clients and redundant display tests stay out of the image. VGASAA requires extra sound hardware. Classic VGAMULTI stays for the rack. VGAGM handles solo playback and the profile rack. Some retained editors and tutors need their corresponding external instruments or lesson files. GAIA recognition and playback still require a bench check. Profiles are per application. Do not assume every older utility reads VGAGM settings.

## Terminals

Put plain text WIFI.CFG on the physical SD root, using one key per line and your own values. The parser accepts SSID up to 32 characters and PASSWORD of 8–63 characters. Keep secrets off GitHub.

    SSID=your-network
    PASSWORD=replace-this-value
    HOST=192.168.1.50
    PORT=23
    FILE_MANAGER=NO

Use FILE_MANAGER=YES only for intended transfers on a trusted LAN. Enable WIFISYNC, wait for READY, finish the transfer and exit before running another client. Telnet and FTP are plaintext. Avoid sending sensitive credentials.

| BW-DOS command | Session display | Telnet type |
|---|---|---|
| TELNET | Atari only 40 × 24, VGA unnecessary | VT100 |
| TERM80 | VGA 80 × 25 | VT102, VT100 family |
| ANSI80 | VGA 80 × 25 | ANSI with colour and PC line graphics |
| VT200 | VGA 80 × 30 | VT220, limited VT200-family controls |

Type HOST:PORT or press Return for the configured host. SELECT disconnects. The Atari supplies keys and connection status in VGA modes. The Pico owns the network session, parser, character cells, scroll regions, colours and cursor. The 40-column client receives changed rows.

The VT200 client uses the former full-height terminal command 23. It supports the common VT102 cursor, editing, margins, tabs, DEC line graphics, rendition and status operations. It adds VT220 identification, private cursor and printer reports, and accepts C1 IND, NEL, HTS, RI, CSI and string delimiters. Replies use seven-bit escapes. Unsupported control strings are consumed. This is partial VT200 support. No 132 columns, downloadable fonts, sixel graphics, protected fields, complete multinational fonts, hardware keypad, UTF-8 or conformance certification. Use seven-bit escape sequences over Telnet when the remote host strips high bits.

## Where the work runs

| Task | Pico 2 W | Atari |
|---|---|---|
| Disk and network | SD I/O, image mapping, Wi-Fi, TCP, Telnet and remote screen state | BW-DOS filesystem, SIO requests, keyboard, local screen |
| Music | Standard MIDI file parsing, scheduling, DIN bytes, optional THRU, VGAGM profiles and channel state, timed SDK clips | Track selection, local graphical meters, legacy application controls |
| Video | VGA timing, DMA framebuffer, drawing primitives, text, Mandelbrot arithmetic and VGAGM screen-code conversion | Native graphics and copying returned display rows |
| Development | Validates and executes complete packets | BASIC interpreter, client logic, DCB construction and error handling |

Use the [PD1 SDK](../sdk/Display.md) for new status screens. VGAGM 0.9.9 uses $E1 for configuration and bars. For legacy requests the Pico converts each requested VGAGM row directly to Atari screen codes when AUX2 bits 7 and 6 are set. The original row format remains for older clients. ESC responses remain binary. The 0.9.7 client requests all 16 heights with AUX2 $E0. Pair it with the matching development firmware. See [VGAGM](VGAGM.md). Repeated colour clears reuse one packed RGB111 word. MANDEL sends one 84-byte request per eight scanlines, 60 requests for a frame. The Pico computes 32 bounded fixed-point iterations per pixel at most. Each strip is independent and can be retried. No second framebuffer is allocated. Other services still share SIO, so close each foreground owner before switching. No throughput or latency claim is based on hardware measurements.

## Acceptance checks

1. Boot with OPTION, check the version, SD, BW-DOS prompt, PATH and DIR on each drive. Confirm original personal media remains separate.
2. Run PICOBUS and VGA8DIAG. Run BOXES and the [four BASIC examples](../sdk/README.md). Check screen return, note-off and the status bytes.
3. Run VGAGM, choose C for the SC-55, use T, then a known file. Check Tab, X, W and profile recall. Test MIDIMON with a keyboard. Use [classic VGAMULTI](VGAMULTI.md) only with suitable rack settings. It may disable SC-55 parts 1 and 10.
4. Check each terminal against a trusted host. Verify dimensions, cursor movement, scroll margins, colours and SELECT. Confirm that TELNET works with VGA disconnected before power-up. Verify WIFISYNC with a disposable D4 file and compare the copy.
5. Review PICOUPD preflight. Exit if the version matches or slots are missing. Never flash to perform an acceptance test.

The build runs software tests and verifies all volume maps and file hashes. The BASIC USR bridge and BOXES example are tested at the SIO boundary. The BASIC interpreter, physical timing, instrument responses, remote hosts and power cycling need a hardware pass. Upstream staging builds a larger compatibility set before repacking. Deploy only the final image and matching firmware.
