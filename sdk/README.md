# picoMIDI SDK · 0.9.16 preview

[BW-DOS 1.5 Atari memory map](Memory-map.md) · [VGA GUI, USB mouse, Studio services and SD library](VGA-GUI.md)

[Application coverage, installation and native generator](Applications.md)

## Required framework for every new application

Start new interactive tools with [the MIDIBEAT GUI contract](VGA-GUI.md). Register each new command in [apps.def](apps.def). Use this SDK whenever the Atari communicates with the Pico. All new applications share the transport. All new Pico-driven Atari panels also use [PD1](Display.md). The service determines the payload, so a disk read or MIDI event upload keeps its own length and meaning.

| Task | Reuse |
|---|---|
| Single service request | [pico.inc](pico.inc) service macros or PICO_CALL. Use PICO_TRANSFER for a runtime descriptor. See [DINLINK](../atari/DINLINK.s). |
| Interactive Atari panel | Start from [panel.s](panel.s) and include [panel.inc](panel.inc). See [VGAGM](../atari/VGAGM.s) for fallback and [PICOMIDI](../atari/PICOMIDI.s) for plain text. |
| Pico reply | Initialise with pd_init and fill with pd_text from [pd.h](pd.h). See [configuration rows](../player/config.inc) and [dispatch](../player/dispatch.inc). |
| Atari BASIC | ENTER the current [PICOLIB.LST](PICOLIB.LST) in a fresh workspace. Call 8000 once and 8770 for each PD1 request. Older disk listings lack this entry point. |

A new application using an existing service needs no new command. If you need a new one, add the definition and wrappers to the SDK first. Document direction, length, ownership, timeout, fields, stop behaviour and compatibility. Test both ends. The [display guide](Display.md) includes the memory map, wire format, code examples and bench checklist.

Use the same SIO services from Atari BASIC and ca65. The Pico runs the network, rasterises graphics and schedules MIDI events. The Atari handles user input and its own display. Use one foreground service at a time. Exit transfers and players before testing.

## Run the examples

Boot the matched factory disk with OPTION. At BW-DOS run BOXES for the assembler example and press a key to close it. With no external cartridge, save work before switching BASIC on. Run these two commands at the DOS prompt.

    BASIC ON
    CAR

At READY, enter the following lines separately. Use NEW before loading a different example. ENTER merges a listing into memory.

    NEW
    ENTER "D2:>VGA>SHAPES.LST"
    RUN

| Listing | What to expect |
|---|---|
| D2:>VGA>SHAPES.LST | Circles centered at (320,240). Type 1 and Return to exit |
| D2:>VGA>MANDEL.LST | The Pico renders one strip per call. Type 1 and Return to exit |
| D2:>MUSIC>NOTE.LST | One quiet middle C on DIN OUT 1, channel 1. State 4 means completed |
| D2:>TOOLS>PROBE.LST | Firmware version and WF1 online flag. This checks status without requesting a join |

Each example includes the library. To write a new client enter D2:>VGA>PICOLIB.LST once, add your own lines below 8000 and finish with END. Save your own work on D4. Use DOS to return. On a PC the readable sources are [basic.txt](basic.txt), [SHAPES](SHAPES.txt), [MANDEL](MANDEL.txt), [NOTE](NOTE.txt) and [PROBE](PROBE.txt). The build converts line endings to Atari $9B. The 88-byte USR routine is from the [pinned BW-DOS bus toolkit](https://github.com/royedmund/Atari-XE-XEGS-BW-DOS/blob/3823e6216a59716bbddf589b93293d6daec8c1fd/PICO/sdk/picobus.bas.txt).

## Call contract

Call GOSUB 8000 once before your first transfer. It allocates PK$ and MC$, sets B to the address of the shared 130-byte packet and uses RESTORE 9000. RESTORE your own DATA before reading it. Reserve variables B, J, V, TG, CM, NB, DR, AL, AH, ST, PK$ and MC$. GOSUB 8100 clears the packet. Pass low/high auxiliary bytes as AL/AH, both reset after every call. ST is 1 on OS success, 0 on a rejected argument, otherwise an SIO error. Check the reply signature and state as well. Calls overwrite the buffer. Finish preparing each packet before the next call.

| BASIC GOSUB | ca65 in [pico.inc](pico.inc) | Command | Direction and bytes | AL / AH |
|---|---|---|---|---|
| 8200 | PICO_CALL PICO_ID,PICO_READ,buf,8,0,2 | $49 | Read 8 | 0 / 0 |
| 8300 | PICO_WIFI buf,action,tag | $71 | Read 48 | Action / alternating $58,$59 |
| 8400 | PICO_INPUT buf,action | $52 | Read 64 | 0 discover, 1 poll, 2 release / 0 |
| 8500 | PICO_GFX buf,action | $74 | Read 12 | 0 probe, 1 open, 2 close / 0 |
| 8600 | PICO_SHAPE buf,op | $75 | Write 84 | 0–9 / 0 |
| 8700 | PICO_MIDI buf,action,gen | $76 | Read 16 | 0 status, 1 open, 2 play, 3 stop, 4 close / generation on play only |
| 8750 | PICO_LOAD buf,page | $77 | Write 128 | Page 0–5 / 0 |
| 8770 | pd_run or PICO_TRANSFER | $78 | Read 64 | Key / $E1 GM or $A1 DIN |

For ca65, start with [boxes.s](boxes.s). Macros take compile-time constants or labels. PICO_CALL writes the OS DCB at $0300 for device $6D unit 1, calls SIOV at $E459 and returns status in A with Z set for success. It clobbers A/X/Y, flags and DCB. The OS handles framing and checksum. Do not call from an interrupt or during another SIO request. In the SDK directory build with cc65.

    ca65 boxes.s -o boxes.o
    ld65 -t none -o BOXES.COM boxes.o

## Packets

All offsets are zero-based. Words are little-endian. Set unused bytes to zero. Use POKE B+offset,value and PEEK(B+offset). For a word W store W-256*INT(W/256) followed by INT(W/256).

- **Identification** starts with MIDI. Major, minor and patch are bytes 4, 5 and 7. Require 0.9.5 for strip operation 9.
- **WF1** returns online at 3 and TCP connected at 4. Start with action 5 for status, then 1 to join, 0 to poll, 2 to exit. Poll within three seconds. The BASIC wrapper alternates tags automatically. For a terminal use 4, 21, 23 or 28 to start 40-column, VT102, VT200 or ANSI respectively. For keys use the ATASCII byte as the action and tags $5A/$5B with the low-level call. In BASIC use CM=113, NB=48, AL=key, AH=TG+2, TG=177-TG and GOSUB 8800. A 40-column update uses a row index at 5 and 40 screen bytes at 8. Draw only rows 0–23. Wi-Fi credentials stay on the physical card.
- **RXM!** version 1 returns flags at 5, count at 6 and queued remainder at 7. Poll more often than every two seconds. Up to six eight-byte records start at 16. Each contains a 32-bit millisecond timestamp, event kind, MIDI status and two data bytes. Release when done.
- **GFX1** version 1 returns ownership at 5. Open before drawing and close afterwards. Renew within 120 seconds. Another foreground service can end the session. Coordinates are 0–639 and 0–479. For ops 0–6 put X, Y, X2, Y2 at offsets 0, 2, 4, 6 and colour at 8. Combine red 4, green 32 and blue 128. Op 0 clears, 1 plots, 2 draws a line, 3 outlines a rectangle, 4 fills one, 5 outlines a circle, 6 fills one. For circles X2 holds radius and Y2 is zero. Rectangles require ordered corners.
- **Special graphics** use alternative layouts. Op 7 takes Y word at 0, height 1–255 at 2 and 80 colours at 4, each eight pixels wide. Op 8 takes text row 0–29, column 0–79, ink and paper at 0–3 then printable ASCII from 4, zero-padded to the end. Op 9 takes strip number 0–59 at byte 0 only. Repeat the same request to redraw a strip.
- **MUS1** version 1 returns ownership at 5, state at 6, DIN status at 7, count at 8, loaded page mask at 9, position at 10 and generation at 11. Open, upload starting at page 0, play with matching generation, poll within three seconds, then close. States 0–5 mean idle, loaded, queued, playing, done and error. Use a new generation for a new clip. Stop and close on failure.
- **Clip pages** have total event count 1–144 at 0, loop flag at 1, duration 50–60000 ms at 2, generation at 4, zeros at 5–7. Each page holds up to 24 five-byte events starting at 8. Store absolute milliseconds, status $80–$EF and two seven-bit data bytes. Keep times ordered and below the duration. Use zero for the unused byte of program change and channel pressure. Supported controllers are 1, 7, 10, 11 and 71–74. Include explicit note-offs. This path excludes arbitrary SysEx. See [NOTE](NOTE.txt) for a complete packet.

Keep poll intervals short. A failed call should end the operation and release the service if acquired. The test suite exercises machine code and packet dispatch. Check keyboard input, BASIC tokenisation, audible output and physical displays on the target machine.
