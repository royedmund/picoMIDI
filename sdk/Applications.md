# Application guide · picoMIDI 0.9.15 preview

> **DESK recovery notice** — The original 0.9.14–0.9.16 launcher can truncate selected programs. Before launching anything, install the [corrected DESK.COM](../firmware/0.9.16/desk-fix/DESK.COM) in D2:>TOOLS. Restore affected programs from clean copies or use a corrected factory image on a spare card. Back up all four drives first. The firmware alone cannot fix this.

## Update an existing system

Confirm PICOUPD READY and back up the card. Put the matching ATARISIO.UPD in the physical UPDATE directory, exit sharing and run PICOUPD from the Atari. Follow the prompts and keep power on until restart. Check version 0.9.15. If the updater is unavailable, stop here. This update file is for an existing A/B installation.

Back up the working image. Extract the applications archive on the PC. Its D2 folders mirror BW-DOS directories inside PICOHD.IMG. Import the files into the matching directories with your image manager while the image is offline. Copying the folders to the FAT32 root will not update BW-DOS. Keep your own files, drives and profiles. The optional factory image is for a spare card and replaces all four drives if installed over the working image.

See [MIDITrack III controls](MIDITrack.md) for the 16-track sequencer.

## Using DESK

Run D2:>TOOLS>DESK.COM or type DESK on a factory installation. Use 1–5 or Tab for groups, minus and equals for rows, plus and asterisk for groups, Return to open and Escape to exit. A mouse click selects a row. Open launches it. Confirm REBOOT or DINLINK a second time. Finish any active transfers first. Programs exit to BW-DOS. Run DESK again to choose another.

The factory disk has 46 COM programs including DESK and five BASIC listings. The [catalogue](apps.def) lists the 45 targets by stable ID.

| Interface | Programs |
|---|---|
| Full interactive VGA | DESK, MIDITRAK, MIDIBEAT, MIDIEDIT, MIDILIVE, VGAGUI |
| OPTION panel for MIDI and controllers | VGAGM, VGAMULTI, MIDIDEV, MIDIDRUM, MIDIMON, MIDISFX, MIDISONG, MIDISYN, AXIOM, AXREC, AXSTUDIO, PIANO, PIANOTUT, CHORDTUT, SONGTUT |
| OPTION panel for GAIA | GAIADIAG, GAIADUMP, GAIAEDIT, GAIALIB, GAIASTUD, GAIAVIEW |
| OPTION panel for communication and diagnostics | PICOBUS, FTP, IPCONFIG, PING, SDCHECK, WIFI, ANSI80, TELNET, TERM80, VT200, VGA8DIAG |
| Original controls after launch | DINLINK, DARK, REBOOT, RMTMIDI, TIMESYNC, BOXES, WIFISYNC, PICOUPD |

Press and release OPTION alone while the foreground program is polling the keyboard. Click one key or Close. Physical keys still work. The panel pauses the foreground loop. Avoid opening it during time-critical recording or terminal traffic. It cannot enter text into OS line editors, replace console switches or approve firmware installation or sharing.

The short MIDI file picker is shared by MIDITRAK, MIDIBEAT, MIDIEDIT and MIDILIVE. Streaming players, terminals, lesson files, patch libraries and transfer tools retain their own file formats and controls. Do not convert those files through the short sequence editor.

## Generator integration

Use [pico.inc](pico.inc) in ca65. Use [pico_native.py](pico_native.py) with the pinned Python 6502 generators. Both build the OS DCB in foreground code, invoke SIOV once per call, clear decimal mode and leave transport status available. Only the Atari accesses ANTIC and CTIA/GTIA. See [Display.md](Display.md) for the PD1 packet and ownership rules.

The preparation step in tools/sdk_clients.py installs the generator in the disposable upstream tree before the image build. It redirects the existing bus registry, BASIC entry, Wi-Fi row loops and maintenance reads at source level. It fails on unfamiliar source blocks. The upstream checkout and existing disks remain untouched.

For a generated application, prefer a named registry binding. It selects the command, direction and timeout and checks DSTATS and service-specific fields. The SDK emitter groups identical immediate values into one LDA followed by several STA instructions. AUX1 and AUX2 must already be saved. Shared read stubs inherit the command and byte count from their calling service. Writes always specify the full descriptor. Do not replay a failed command automatically.

For new panels use PD1. Existing Wi-Fi services send 48-byte WF1 packets with a row index at 5 and native cells at 8. The adapter checks the row before indexing local address tables and skips unchanged cells. It preserves inverse bit 7. A WF1 tag or error field must never be decoded as a PD1 service or activity value. The existing frame already includes the cells, so rendering adds no SIO requests. Local graphics and mixed-mode editors keep their own display lists.

The D1 boot and D2 diagnostic reads are fixed read-only operations. PICOUPD retains local confirmation and the guarded updater commands. WIFISYNC retains its READY gate. The application kit grants no new write permissions.

## Regression checks

Run tests/native_sdk.py from the prepared BW-DOS tree with py65 installed. It checks both DCB directions, sector sizes, the error sign, invalid row numbers, border preservation, inverse text and zero screen stores for an identical poll. The image builder validates the four volumes and hashes all D2 files. Test on a spare card before replacing a known working setup. Check a tutor, an editor, VGAMULTI, an 80-column terminal and SELECT to exit sharing. Opening an updater for a status check does not require approving an installation.
