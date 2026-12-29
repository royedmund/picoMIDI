# Pico to Atari display guide · PD1 · picoMIDI 0.9.16

[BW-DOS 1.5 Atari memory map](Memory-map.md) · For new VGA services use [VGA GUI and Studio](VGA-GUI.md), including its phase bit and unsaved-exit rules.

## What happens when you mute a channel

With playback stopped, press K to select input 2, then M. The Atari sends the key with its next screen request. The Pico changes its routing state, updates the two VGA views and prepares a 40-character Atari row. The Atari highlights the selected line, shows [MUTED] and keeps the other fifteen meters running. Press M again to undo the change. W saves the profile.

The Pico has no memory or register access to the Atari over SIO. The Atari 6502 requests data and writes its own display RAM. ANTIC fetches the display list and character cells. CTIA or GTIA supplies colours and priority. The Pico drives VGA independently. Switching Player and Files with Tab or V leaves the Atari display list alone.

VGAGM shows the player’s routing decisions. An instrument name can come from a manual profile. PC is the one-based program tracked per input, initially 001. A program change on a shared destination can affect other inputs too. An RD-6 route uses --- because its notes select sounds. Velocity is recent note activity after routing and mute checks. These values cannot establish what patch the receiving synthesizer actually has loaded.

## Shared application contract

Use [pico.inc](pico.inc) for foreground SIO, [panel.inc](panel.inc) for text panels and [pd.h](pd.h) for Pico producers. Keep player-specific choices outside the renderer. VGAGM uses the configuration service. The optional PICOMIDI client uses the same renderer with plain text. DINLINK needs just a single existing transfer. Classic VGAMULTI, terminals and disk diagnostics now use the [native SDK](Applications.md) with their existing service payloads.

1. Build a fresh 12-byte DCB at $0300 for every call. The OS overwrites DSTATS. Use SIOV at $E459 in the main loop, with interrupts and normal OS VBI enabled. Never enter it from a DLI, VBI or a second transaction.
2. Use device $6D, unit 1, command $78, direction $40 (read), RAM buffer address, timeout 5, unused byte 0, length 64 little-endian, then AUX1 and AUX2. The OS sends the command frame and handles acknowledgement, completion and checksums. The Pico replies only when polled.
3. AUX1 is 63 (question mark) for startup, zero for idle, or a single ATASCII key. Lowercase letters become uppercase. Tab is 127, Return 155, Escape 27. AUX2 selects $E1 for VGAGM or $A1 for PICOMIDI. Starting a service can acquire MIDI and close Wi-Fi sharing. Stop other foreground services first.
4. Validate SIO status, signature, version, echoed service, row and flags before using any payload. Never use a received address as a pointer. Copy changed cells only. A poll can update all 16 bars even when its text row belongs to another channel.
5. On Escape repeat Escape while flag 2 is returned. Flag 4 finishes shutdown. Restore video on error too. A failed read cannot tell you if the Pico already acted on a key. Do not blindly repeat an edit. Check playback if the link fails.

### 64-byte reply

| Offset | Meaning |
|---|---|
| 0–1 | ASCII P D ($50 $44) |
| 2 | Version 1 |
| 3 | Echo of AUX2 |
| 4 | Row 0–23 chosen by the producer |
| 5 | 0 plain, 1 with bars, 2 stopping, 4 closed. Only the last two are valid for Escape |
| 6–7 | Reserved, send zero |
| 8–47 | 40 native screen codes, padded with spaces (code 0), no terminator |
| 48–63 | One fill width per input, 0–8, in channel order. Zero for plain packets |

For printable ASCII 32–95 subtract 32. Keep 96–126. The helper replaces other bytes with a blank. Set bit 7 for inverse. For example, A is $21 and an inverse blank is $80. Avoid PRINT or CIO conversion of native codes.

VGAGM uses rows 0–2 for profile, device details and capabilities. Row 3 labels the columns. Rows 4–19 show inputs 1–16, destinations, parts, programs and instruments. With flag 1 the Atari owns columns 32–39 on these rows. Row 20 expands the selected channel, 21 shows song or rhythm status, 22 shows messages and 23 lists keys. The Pico interleaves priority rows with a continuous sweep so a missed change can recover.

At 19,200 baud with ten serial bits per byte, 64 data bytes alone take 33.3 ms. A 24-row sweep takes at least 0.8 seconds before command, response and software overhead. Text settles progressively. Meters travel every poll. The 60 Hz VGA refresh rate is independent of this link.

## How the 6502 sets up video

The supplied code runs in writable RAM at $4800. Reserve a private 1 KiB window at $6000–$63FF or set PD_SCREEN to another free 1 KiB boundary above the program. Check DOS, BASIC, cartridge and application allocations before moving it. The window is scratch space and its old contents are lost. Keep the prior screen and display list outside it.

| RAM or OS shadow | Hardware | Role |
|---|---|---|
| $6000–$63BF | ANTIC screen fetch | 24 rows of 40 bytes. Address = $6000 + 40 × row + column |
| $63C0–$63DF | ANTIC display list | Three $70 blank instructions, $42 with screen address, 23 more $02 rows, $41 with list address |
| $022F SDMCTL | $D400 DMACTL | Blank for pointer changes, then $22 for normal width playfield DMA |
| $0230–$0231 SDLSTL/H | $D402–$D403 DLISTL/H | Low then high address of list |
| $02F4 CHBAS, $02F3 CHACT | $D409 CHBASE, $D401 CHACTL | OS character set at $E000 and inverse text handling |
| $026F GPRIOR | $D01B PRIOR | Normal playfield priority |
| $02C5, $02C6, $02C8 | $D017, $D018, $D01A | Mode 2 text brightness, paper colour and border |

The OS vertical blank routine copies the shadows to video hardware. Direct hardware-only writes would be overwritten. The client waits for RTCLOK low byte $14 to change, switches pointers with playfield DMA off and restores all nine saved bytes on exit. It leaves SAVMSC ($58), the old screen contents and interrupt vectors alone. Avoid concurrent CIO screen output, custom DLIs and disabled VBI. The row and bar loops patch their own absolute indexed operands from a validated 24-entry table. This saves zero page and avoids per-character OS calls. They are neither reentrant nor ROM-safe.

## Reuse in a BW-DOS application

This minimal ca65 client uses VGAGM as its service. The ready-to-build source is [panel.s](panel.s). Carry set on return means the initial exchange failed. The production VGAGM tries the previous $E0 meters and then the $C0–$D7 browser only at startup. Older clients still request 40 bytes.

    .include "pico.inc"
    .segment "CODE"
    .word $ffff,$4800,finish-1
    .org $4800
    start:
        jsr pd_run
        rts
    PD_SERVICE = PD_GM
    .include "panel.inc"
    finish:
    .word $02e0,$02e1,start

Build from the SDK directory.

    ca65 panel.s -o panel.o
    ld65 -t none -o PANEL.COM panel.o

In BASIC use the updated PICOLIB.LST. This short example reads the first row number, then closes the service. It does not reserve the assembler screen or write into BASIC memory outside its packet.

    10 GOSUB 8000:AL=63
    20 AH=225:GOSUB 8770:IF ST<>1 THEN END
    30 IF PEEK(B)<>80 OR PEEK(B+1)<>68 OR PEEK(B+2)<>1 OR PEEK(B+3)<>225 THEN END
    40 IF PEEK(B+4)>23 THEN END
    50 IF PEEK(B+5)=4 THEN END
    60 IF PEEK(B+5)<2 THEN PRINT "ROW ";PEEK(B+4)
    70 AL=27:GOTO 20

For a new service allocate an unused AUX2 outside the legacy row ranges, register it in both SDK headers and explicitly dispatch it in player/dispatch.inc. Choose the correct owner before calling a controller. Bit 6 currently selects the GM controller. Do not let an unrelated service fall through to either MIDI controller. Initialise all 64 bytes with pd_init, use pd_text, supply bounded bar widths and implement stop acknowledgements. Add a host fixture and exercise the actual COM in tests/atari.py. Keep old sizes and command meanings stable.

## Bench check

Start with the volume low. Verify all 16 channel numbers and a known device ID. Change a destination with O while stopped and undo it. Play a local file, switch VGA pages repeatedly and check the meters. Stop with X, exit with Escape and verify DOS colours and text. Reopen VGAGM. Check both PAL and NTSC when available. Emulated OS calls cannot verify physical SIO timing, display geometry or MIDI output.

## Desktop and modal keys

DESK uses Studio service $E6 with phase $08 or $00. On exit flag 4, byte 6 is zero for cancellation or a one-based apps.def ID. Check its range and byte 7 (ID XOR $FF) before using it. The 6502 restores ANTIC and selects a compiled D2 path. It passes the path to BW-DOS via IOCB 1, XIO 40 with AUX1 4 (read only) and AUX2 0 (INIT and RUN). AUX1 8 opens for output and can truncate the selected program. Never execute text from the wire.

The compatibility keypad uses $6D, unit 1, command $78, 64 bytes read, timeout 3, AUX2 $E7 without phase. AUX1 is the application ID or zero to close. Use PICO_PAD, pico_native.pad or BASIC AH=231, AL=ID, GOSUB 8770 after initialisation. See pad.s. Require PD version 1, service $E7 and row zero. Flag zero means poll again. Flag 4 returns a raw CH code 0–63 in byte 6 and its complement in byte 7, or $FF to cancel. Acknowledge with AUX1 zero even on cancellation. Do not interpret a scan code as ATASCII. Firmware retains a click across retries and restores the saved area on close, unrelated bus traffic or 1.5 seconds without polling.

The build adapts selected keyboard reads in the pinned binaries. Reserve 512 bytes at $3800 ($6800 for GAIALIB, GAIASTUD and MIDISYN). Review runtime scratch space and polling sites again when changing the upstream revision. Test the actual COM files with tests/test_gui_clients.py. The emulator stops at CIOV and cannot certify the DOS loader or a physical USB mouse.

## MIDITrack

Use PD_TRACK ($F0) with the Studio protocol. The first read is device $6D, unit 1, command $78, 64 bytes, AUX1 63, AUX2 $F8. Alternate $F0 and $F8 on subsequent calls and repeat the same phase on retries. In ca65 define PD_SERVICE = PD_TRACK and STUDIO = 1 before panel.inc. In BASIC initialise with GOSUB 8000, SQ=0, SV=240, AL=63 and GOSUB 8790. Poll with AL=0 or an ATASCII key. Validate ST=1, PD1, service 240 and row 0–23. Activity bytes 48–63 correspond to tracks. Flag 4 acknowledges exit. Escape can require a second press when dirty.

The existing Studio gate and five-second abandoned-session timeout apply. Never retry an edit with a new phase after a failed reply. On invalid packets restore the display and return to DOS. The release path drains notes and releases USB and DIN. See [controls and limits](MIDITrack.md).
