# BW-DOS 1.5 memory map for picoMIDI

**Atari XE / XEGS · 6502 · corrected 0.9.16 factory image**

For a new Studio client, start at `$4800` and reserve `$6000–$63FF` for the Atari panel. Check the live RAM limits before using either region. The stock startup sequence in this image leaves **MEMLO at `$21D4` (8660)** in emulation. Extra resident programs can raise it.

[Address map](#address-map) · [Startup](#startup) · [DOS and I/O](#dos-and-io) · [Dual displays](#dual-displays) · [All 46 programs](#program-load-ranges)

All addresses are hexadecimal unless marked decimal. Ranges include both endpoints. Two-byte values store the low byte first. The map describes the 64 KiB CPU address space with the Atari OS enabled. The Pico's RAM, VGA framebuffer, MIDI event storage and four SD-backed drives are separate from that address space.

## Address map

| CPU addresses | Owner and use |
|---|---|
| `$0000–$00FF` | Zero page. OS, DOS and language runtime pointers and scratch. The PD1 panel uses no private zero-page allocation. |
| `$0100–$01FF` | 6502 stack, growing downward. Includes interrupt and OS call frames. |
| `$0200–$02FF` | OS vectors, display shadows, keyboard state, loader vectors and RAM limits. |
| `$0300–$03FF` | OS I/O workspace, device table, SIO DCB and CIO channels. |
| `$0400–$05FF` | OS buffers, editor and floating-point workspace. Preserve when using OS services. |
| `$0600–$06FF` | Page six. Check for existing machine-language helpers or driver use before allocating. |
| `$0700–$07DF` | BW-DOS identification, command table, command buffers and D: handler vectors. |
| `$07E0–$16E6` | Resident BW-DOS code and workspace, including the command processor and CIO routines. |
| `$16E7–$19E6` | Three 256-byte DOS sector buffers. Their base is stored at `$0742`. |
| `$19E7–$1EDD` | Remainder of the resident kernel, including file management. |
| `$1EDE–$1EFF` | Alignment gap below the installed path driver. Leave reserved. |
| `$1F00–$20FF` | PATH.SYS resident code and path data. |
| `$2100–$21D3` | CLOCK.SYS resident area with the factory startup options. |
| `$21D4–$3FFF` | Lower application RAM on this boot. Some clients load at `$3000` or put a keypad helper at `$3800`. |
| `$4000–$7FFF` | Main application region. On a 130XE, bank switching can replace this entire 16 KiB window for the CPU or ANTIC. Keep the base bank visible for Studio. |
| `$8000–$9FFF` | Upper RAM used by many clients for data and displays. A cartridge can occupy this area. |
| `$A000–$BFFF` | BASIC, game or cartridge mapping, or RAM. The OS may place its screen and display list near the top of available RAM. |
| `$C000–$CFFF` | XL/XE OS ROM under the normal OS mapping. |
| `$D000–$D7FF` | Hardware and expansion I/O. See the register table below. |
| `$D800–$FFFF` | OS ROM including floating point, character sets, jump table and CPU vectors. Self-test and ROM banking can change the visible map. |

### Hardware pages

| Address | Function |
|---|---|
| `$D000–$D0FF` | GTIA, including console keys at `$D01F` |
| `$D100–$D1FF` | Parallel bus device registers on supported systems |
| `$D200–$D2FF` | POKEY audio, timers, keyboard and serial I/O. Leave serial timing to the OS during SIO. |
| `$D300–$D3FF` | PIA. PORTB at `$D301` controls memory mapping on XL/XE systems. |
| `$D400–$D4FF` | ANTIC DMA, display list and character control |
| `$D500–$D5FF` | Cartridge control and bank selection |
| `$D600–$D7FF` | Reserved or expansion-dependent I/O |

## Startup

| Stage | MEMLO | DOSINI | What remains resident |
|---|---|---|---|
| XBW15.DOS initialised | `$1EDE` | `$0A53` | Kernel and buffers |
| PATH.SYS installed | `$2100` | `$1F00` | Two pages plus alignment |
| CLOCK.SYS ON | `$21D4` | `$2100` | Clock driver chained to PATH |

The installer addresses are temporary. PATH.SYS loads at `$3000–$3508` and CLOCK.SYS subsequently loads at `$3000–$342D`. Both relocate their resident parts below the new MEMLO. STARTUP.BAT then invokes TIMESYNC and DARK. The search order is D1:>DOS, D2:>TOOLS, D2:>MUSIC, D2:>COMMS, D2:>VGA.

### Check a live machine

In Atari BASIC, these read-only commands print decimal addresses. BASIC itself changes the memory available to an application.

```basic
? PEEK(743)+256*PEEK(744)
? PEEK(741)+256*PEEK(742)
? PEEK(88)+256*PEEK(89)
? PEEK(560)+256*PEEK(561)
```

The results are MEMLO, MEMTOP, the OS screen base and the display-list address, in that order. For a DOS machine-code program, keep allocations at or above live MEMLO and below MEMTOP. Exclude any mapped ROM, cartridge, active display, language workspace or other reserved area. An absolute COM load can overwrite memory before its first instruction executes.

## DOS and I/O

| Location | Meaning |
|---|---|
| `$000A–$000B` | DOSVEC points to `$0726` on this kernel. |
| `$000C–$000D` | DOSINI points to the reset chain. Preserve installed drivers. |
| `$0012–$0014` | RTCLOK. The panel waits for the low byte at `$14` to change. |
| `$0020–$002F` | OS zero-page copy of the active IOCB during CIO. |
| `$0058–$0059` | SAVMSC, OS screen base. PD1 leaves this pointer alone. |
| `$006A` | RAMTOP, first page above the OS RAM allocation. |
| `$02E0–$02E1` | RUNAD, program entry after loading. |
| `$02E2–$02E3` | INITAD, initialisation entry during segmented loading. |
| `$02E5–$02E6` | MEMTOP, upper boundary of available OS application RAM. |
| `$02E7–$02E8` | MEMLO, first byte above the current resident allocation. |
| `$02FC` | CH, keyboard scan code. `$FF` means no pending key. |
| `$0300–$030B` | Device control block for SIOV at `$E459`. |
| `$031A–$033A` | HATABS device-handler table. |
| `$0340–$03BF` | Eight 16-byte IOCBs. CIOV at `$E456` takes X = channel × 16. |

### BW-DOS page seven

| Location | Meaning in this build |
|---|---|
| `$0700–$0705` | Compatibility and version bytes. DESK checks for ASCII BW at `$0703–$0704`. Version byte `$0705` is `$15`. |
| `$0706–$0709` | GETTD and SETTD vectors. CLOCK.SYS redirects them to `$2179` and `$212C`. |
| `$0726`, `$0729` | COMTAB command processor and filename parser jump entries |
| `$0730` | BUFOFF, current command-line offset |
| `$0740–$0741` | TRUN, saved run address |
| `$0742–$0743` | Pointer to the first sector buffer |
| `$0744–$0745` | SMEMLO, initial DOS boundary. Use live MEMLO after drivers load. |
| `$0747–$0762` | COMFNAM, 28-byte filename buffer |
| `$0763–$0764` | RUNLOC, target for the DOS RUN command |
| `$0765–$07A4` | LBUF, 64-byte command line |
| `$07CB–$07D6` | D: handler table. The special-command vector at `$07D5` stores entry minus one. |

### DESK launch sequence

[DESK](../atari/DESK.s) restores the Atari display, resolves a validated application ID through its local path table, and passes IOCB 1 to CIOV with X = `$10`. The loader may overwrite DESK at `$4800`, so the handoff uses a tail jump.

| IOCB 1 | Required value |
|---|---|
| `$0352` | ICCOM = `$28` (40 decimal), BW-DOS binary load |
| `$0354–$0355` | ICBAL/H points to the D2 path terminated by ATASCII `$9B` |
| `$0358–$0359` | ICBLL/H = `$001C` (28 decimal) |
| `$035A` | ICAX1 = **`$04` for read**. `$08` opens for output and can truncate the selected file. |
| `$035B` | ICAX2 = `$00` for INIT and RUN |

The SIO DCB uses a different layout. Its bytes at `$0300–$030B` are device, unit, command, status/direction, buffer low/high, timeout, reserved, length low/high and AUX1/AUX2. For PD1 use the [SDK transfer macros](pico.inc) with a 64-byte read, device `$6D`, unit 1 and command `$78`. SIO read direction is `$40`. Keep that value distinct from the CIO file mode above.

## Dual displays

| Region | Studio use |
|---|---|
| `$4800–$4A38` | MIDITRAK, MIDIBEAT, MIDIEDIT, MIDILIVE or VGAGUI, one at a time |
| `$4800–$4EB8` | DESK while the launcher is running |
| `$6000–$63BF` | 960 Atari screen bytes. Zero-based cell address is `$6000 + 40 × row + column`. |
| `$63C0–$63DF` | 32-byte ANTIC display list |
| `$63E0–$63FF` | Remaining 32 bytes. Panel startup clears the entire 1 KiB window. |

The [panel](panel.inc) saves and restores SDMCTL (`$022F`), SDLSTL/H (`$0230–$0231`), GPRIOR (`$026F`), colours (`$02C5`, `$02C6`, `$02C8`), CHACT (`$02F3`) and CHBAS (`$02F4`). The VGA display and USB mouse run on the Pico. See [PD1 display setup](Display.md) for register details and [MIDITrack](MIDITrack.md) for sequencer controls.

## Program load ranges

These are the actual binary segments from the corrected D2 image, sorted by address. The table omits the loader vector writes and shows the effective RUN entry separately. It does **not** include runtime allocations such as the PD1 screen. Overlap between separately launched applications is expected. The keypad adapter uses `$3800–$38FA` or `$6800–$68FA` where present.

| Program | D2 folder | RUN | Loaded bytes |
|---|---|---|---|
| ANSI80.COM | COMMS | `$4000` | `$3800–$38FA`, `$4000–$460F`, `$8400–$841F` |
| AXIOM.COM | MUSIC | `$4000` | `$3800–$38FA`, `$4000–$4AD2`, `$6000–$603F`, `$8000–$83FF`, `$8400–$84F5`, `$8600–$8677`, `$8800–$8BFF` |
| AXREC.COM | MUSIC | `$4000` | `$3800–$38FA`, `$4000–$4CD6`, `$6000–$604F`, `$8000–$83FF`, `$8400–$84CB`, `$8600–$8677`, `$8800–$8BFF` |
| AXSTUDIO.COM | MUSIC | `$4000` | `$3800–$38FA`, `$4000–$5594`, `$7000–$7077`, `$8000–$83FF`, `$8400–$84A1`, `$8600–$8677`, `$8800–$8BFF` |
| BOXES.COM | VGA | `$4800` | `$4800–$4977` |
| CHORDTUT.COM | MUSIC | `$4000` | `$3800–$38FA`, `$4000–$61D0`, `$7000–$7077`, `$8000–$83FF`, `$8400–$8477`, `$8800–$8BFF`, `$8C00–$8C7F`, `$9000–$9EFF` |
| DARK.COM | TOOLS | `$4000` | `$4000–$4034` |
| DESK.COM | TOOLS | `$4800` | `$4800–$4EB8` |
| DINLINK.COM | MUSIC | `$4800` | `$4800–$4866` |
| FTP.COM | TOOLS | `$4000` | `$3800–$38FA`, `$4000–$443C`, `$8400–$8573`, `$8600–$8677`, `$8800–$8BFF` |
| GAIADIAG.COM | MUSIC | `$4000` | `$3800–$38FA`, `$4000–$47EC`, `$6000–$604B`, `$8000–$83FF`, `$8400–$8549`, `$8600–$8677`, `$8800–$8BFF` |
| GAIADUMP.COM | MUSIC | `$4000` | `$3800–$38FA`, `$4000–$4E29`, `$6000–$604B`, `$8000–$83FF`, `$8400–$84A1`, `$8600–$8677`, `$8800–$8BFF` |
| GAIAEDIT.COM | MUSIC | `$4000` | `$3800–$38FA`, `$4000–$5640`, `$6400–$67FF`, `$6C00–$6C4B`, `$7000–$7EFF`, `$8000–$83FF`, `$8400–$8477`, `$8480–$84DF`, `$8500–$8EFF`, `$9000–$9EFF` |
| GAIALIB.COM | MUSIC | `$3000` | `$3000–$5016`, `$6400–$67FF`, `$6800–$68FA`, `$6C00–$6C4B`, `$7000–$7EFF`, `$8000–$83FF`, `$8400–$8477`, `$8480–$84DF`, `$8500–$8EFF`, `$9000–$9EFF` |
| GAIASTUD.COM | MUSIC | `$3000` | `$3000–$5163`, `$6400–$67FF`, `$6800–$68FA`, `$6C00–$6C4B`, `$7000–$7EFF`, `$8000–$83FF`, `$8400–$8477`, `$8480–$84DF`, `$8500–$8EFF`, `$9000–$9EFF` |
| GAIAVIEW.COM | MUSIC | `$4000` | `$3800–$38FA`, `$4000–$4C20`, `$6000–$604B`, `$6400–$67FF`, `$7000–$7EFF`, `$8000–$83FF`, `$8400–$8477`, `$8480–$84DF`, `$8500–$8EFF`, `$9000–$9EFF` |
| IPCONFIG.COM | TOOLS | `$4000` | `$3800–$38FA`, `$4000–$45B9`, `$8400–$8573`, `$8600–$8677`, `$8800–$8BFF` |
| MIDIBEAT.COM | MUSIC | `$4800` | `$4800–$4A38` |
| MIDIDEV.COM | MUSIC | `$4000` | `$3800–$38FA`, `$4000–$4AC4`, `$6000–$604B`, `$8000–$83FF`, `$8400–$84B6`, `$8600–$8677`, `$8800–$8BFF` |
| MIDIDRUM.COM | MUSIC | `$4000` | `$3800–$38FA`, `$4000–$5CD0`, `$8400–$841F`, `$8500–$92CF` |
| MIDIEDIT.COM | MUSIC | `$4800` | `$4800–$4A38` |
| MIDILIVE.COM | MUSIC | `$4800` | `$4800–$4A38` |
| MIDIMON.COM | MUSIC | `$4000` | `$3800–$38FA`, `$4000–$4A09`, `$6000–$603F`, `$8000–$83FF`, `$8400–$84F5`, `$8600–$8677`, `$8800–$8BFF` |
| MIDISFX.COM | MUSIC | `$4000` | `$3800–$38FA`, `$4000–$4DAA`, `$8400–$841F` |
| MIDISONG.COM | MUSIC | `$4000` | `$3800–$38FA`, `$4000–$4CE4`, `$8400–$841F` |
| MIDISYN.COM | MUSIC | `$3000` | `$3000–$56D3`, `$6400–$67FF`, `$6800–$68FA`, `$6C00–$6C4B`, `$7000–$7EFF`, `$8000–$83FF`, `$8400–$8477`, `$8480–$84DF`, `$8500–$8EFF`, `$9000–$9EFF` |
| MIDITRAK.COM | MUSIC | `$4800` | `$4800–$4A38` |
| PIANO.COM | MUSIC | `$4000` | `$3800–$38FA`, `$4000–$4A06`, `$6000–$603F`, `$8000–$83FF`, `$8400–$84F5`, `$8600–$8677`, `$8800–$8BFF` |
| PIANOTUT.COM | MUSIC | `$4000` | `$3800–$38FA`, `$4000–$65A1`, `$7000–$7077`, `$8000–$83FF`, `$8400–$841F`, `$8800–$8BFF`, `$8C00–$8C7F` |
| PICOBUS.COM | TOOLS | `$4000` | `$3800–$38FA`, `$4000–$4A3D`, `$6000–$604B`, `$8000–$83FF`, `$8400–$851F`, `$8600–$8677`, `$8800–$8BFF` |
| PICOUPD.COM | TOOLS | `$4000` | `$4000–$4DCC`, `$6000–$607F`, `$8000–$83FF`, `$8400–$8573`, `$8600–$8677`, `$8800–$8BFF` |
| PING.COM | TOOLS | `$4000` | `$3800–$38FA`, `$4000–$4461`, `$8400–$855E`, `$8600–$8677`, `$8800–$8BFF` |
| REBOOT.COM | TOOLS | `$4000` | `$4000–$4002` |
| RMTMIDI.COM | MUSIC | `$4000` | `$3800–$38FA`, `$4000–$4413`, `$5000–$52D6`, `$6000–$7FFF`, `$8000–$83FF`, `$8400–$841F`, `$8800–$8BFF` |
| SDCHECK.COM | TOOLS | `$4000` | `$3800–$38FA`, `$4000–$47CF`, `$8400–$8573`, `$8600–$8677`, `$8800–$8BFF` |
| SONGTUT.COM | MUSIC | `$4000` | `$3800–$38FA`, `$4000–$6048`, `$7000–$7077`, `$8000–$83FF`, `$8400–$8477`, `$8800–$8BFF`, `$8C00–$8C7F`, `$9000–$9EFF` |
| TELNET.COM | COMMS | `$4000` | `$3800–$38FA`, `$4000–$43B0`, `$8400–$841F` |
| TERM80.COM | COMMS | `$4000` | `$3800–$38FA`, `$4000–$45AE`, `$8400–$841F` |
| TIMESYNC.COM | TOOLS | `$4000` | `$4000–$44ED` |
| VGA8DIAG.COM | VGA | `$4000` | `$3800–$38FA`, `$4000–$4837`, `$8400–$841F` |
| VGAGM.COM | MUSIC | `$4800` | `$3800–$38FA`, `$4800–$4E51` |
| VGAGUI.COM | VGA | `$4800` | `$4800–$4A38` |
| VGAMULTI.COM | MUSIC | `$4000` | `$3800–$38FA`, `$4000–$5125`, `$7300–$734D`, `$7400–$77BF`, `$8800–$8BFF` |
| VT200.COM | COMMS | `$4000` | `$3800–$38FA`, `$4000–$45AE`, `$8400–$841F` |
| WIFI.COM | TOOLS | `$4000` | `$3800–$38FA`, `$4000–$45BE`, `$8400–$8573`, `$8600–$8677`, `$8800–$8BFF` |
| WIFISYNC.COM | TOOLS | `$4000` | `$4000–$4722`, `$8400–$855E`, `$8600–$8677`, `$8800–$8BFF` |

The RMTMIDI row includes the SDK update. It reserves an additional `$5800–$5AFF` at runtime for six 128-byte MUS1 pages. The earlier offline build lacked the keypad and clip extension.

## Verification and references

The original startup measurements use the corrected 0.9.16 factory image with SHA-256 `7a087bafd9b988f5a6fd055f61abe374bf066d6e3a3e1bcc9d82129ef1ec8b7c`. The BW-DOS kernel and both installers ran under py65 with simulated OS services. The driver addresses are specific to that configuration. Confirm live pointers after any startup changes.

- [BW-DOS 1.5 kernel sources](https://github.com/royedmund/Atari-XE-XEGS-BW-DOS/tree/3823e6216a59716bbddf589b93293d6daec8c1fd/DISKS/upstream/1.5) and [PATH driver](https://github.com/royedmund/Atari-XE-XEGS-BW-DOS/blob/3823e6216a59716bbddf589b93293d6daec8c1fd/PICO/tools/build_bw_path.py)
- [Altirra Hardware Reference Manual](https://www.atari800xl.eu/docs/reference/altirra-hardware-reference-manual.pdf) for hardware decoding and bank switching
- [Factory image builder](../tools/edition.py) and [BW-DOS loader test](../tests/desk_load.py) for the packaged binaries and all 45 menu targets
