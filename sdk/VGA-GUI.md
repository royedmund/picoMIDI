# picoMIDI VGA GUI and Studio SDK · 0.9.16 preview

## Standard for new applications

1. Add the D2 path and a stable ID to apps.def. Append new IDs without renumbering existing ones. Update the build and client tests together.
2. Follow studio/studio.c. Keep state in the controller, route clicks and ATASCII to the same actions, draw through gui.h and use the common USB adapter. Keep a keyboard path for each action. Do not add application-specific USB drivers.
3. For short MIDI material use uiFiles(gui, library) from ui_files.h. Dispatch FILES_LIST selection, + and * paging, Return to open and Tab to cancel. Accept both 9 and Atari 127 for Tab. The view only reads the current page. On core 0 stop transport before listing, loading or saving with sd_midi.h. Reject invalid indices, preserve unsaved work and verify a new copy before reporting success.
4. Run tests/run.sh and the packaged client checks. Test unplug, cancellation, a full card, stale selection, display restoration and return to DOS on the target. See [coverage](Applications.md) and [wire format](Display.md).

## MIDIBEAT · Behringer RD-6

Set the RD-6 receive channel and any recording controller to 10. Connect Pico DIN OUT 1 to the RD-6 MIDI IN. Stop the machine's own sequencer. MIDIBEAT plays the grid as external triggers. Its transport controls the Pico pattern locally. There is no remote analogue parameter editing, clock transmission, pattern dump or SysEx setup.

| Key | Voice | MIDI note |
|---|---|---|
| 1 | Bass Drum | 36 |
| 2 | Clap | 39 |
| 3 | Snare Drum | 40 |
| 4 | Closed Hi-Hat | 42 |
| 5 | Low Tom | 45 |
| 6 | Open Hi-Hat | 46 |
| 7 | High Tom | 50 |
| 8 | Cymbal | 51 |

Click to toggle a hit, right-click to erase, or select a lane with 1–8 or minus/equals. Plus and asterisk move between steps. Return toggles. J/K change pages. Adjust velocity with < and >. A/Q shorten or extend the MIDI note gate. Analogue decay remains a hardware control. Space plays or stops, X stops, L loops, M mutes the kit, R records DIN, Tab opens Files and W saves a verified copy.

PD1 service $E3 and its phase bit are unchanged. Rows 4–11 and activity bytes 48–55 follow voice order. Remaining activity bytes are zero. Note On $99 and Note Off $89 are restricted to this table. Stop and mute use All Notes Off $B9 $7B $00. Program, sustain and CC74 controls are unavailable. Other modules listening on channel 10 will also hear these messages.

Channel 10 is exclusively for the eight triggers above. Note 38 is skipped, never substituted for 40. Files retain General MIDI channel messages on 1–9 and 11–16, even if they contain no RD-6 hits. They play through DIN OUT 1 with their own programs, controllers and pitches and are included in verified copies. The grid, meters, mute and DIN recording target only the kit. Use MIDIEDIT to change backing parts. Stop releases sustain and sends All Notes Off on used backing channels. Keep the GM receiver off channel 10 to prevent doubled drums.

From 0.9.16, unsupported channel 10 events and SysEx stay silent in MIDIBEAT and remain in saved copies alongside metadata. The original is unchanged.

## Studio display and scheduling

MIDIBEAT, MIDIEDIT, MIDILIVE and VGAGUI use the shared clear_font.h bitmap face in 8 × 16 logical cells. Each glyph starts as seven rows of five bits. A lit bit paints two adjacent columns, and each row repeats twice. This leaves a gap between adjacent characters. Unlisted punctuation uses the terminal face. Other applications retain their existing fonts.

Start at 640 × 480. With transport stopped press H for experimental 800 × 600. Press H again to return even if VGA loses sync. A new session starts at 640 × 480. The 5:4 coordinate conversion preserves the logical mouse grid and 16 steps. It adds physical pixels while retaining the same controls. Both modes target about 60 Hz. The higher mode uses positive sync and 10 RGB111 pixels per DMA word. See [display timings](https://projectf.io/posts/video-timings-vga-720p-1080p/). The monitor may briefly blank on a mode change.

Core 0 handles SIO and stopped-transport FatFs operations. Core 1 owns the Studio model, DIN, USB host and drawing. Only exchange requests and replies via the atomic mailbox. While the SD request is pending the worker waits for core 0, so card latency can still delay input. Keep applications polling PD1 during playback. The five-second lost-host timeout still applies.

For a new Studio view follow present() in studio/studio.c. Apply input once, mark the model dirty and paint without changing application state. Compose one 30-scanline strip in terminal scratch RAM, compare and copy changed words with uiPresentStrip, then service MIDI and USB before the next strip. The cursor has its own saved background. The worker checks for redraws every 16.7 ms and can force an update for a key. DMA scans continuously. This avoids live clear-and-repaint cycles, but cannot guarantee tear-free frames or fixed MIDI latency.

The 800 mode uses 192,000 bytes instead of 153,600. Its extra rows overlap Axiom file conversion scratch. Never start the codec while Studio owns VGA. Release the display on exit before accepting other services. The strip buffer reuses 9,600 bytes from the terminal cell cache. No second full framebuffer is required.

## Start with the controls

Run VGAGUI on the Atari and look at VGA. Move the pointer to each corner and watch X and Y. Press each button separately and check L, M and R. The wheel figure is the most recent report's delta. Drag the cyan title bar, tick Lock frame, and try dragging again. Move the level slider sideways or drag the round knob vertically. The stepper, meter and progress bar follow the value. Toggle Enabled to gate the meter. Choose an accent from the list. Click About and check that the background controls cannot be activated until Close. Press Esc to return to BW-DOS.

The software target is one directly connected boot-compatible USB HID mouse on a Pico 2 W with a suitable powered USB host arrangement. There is no PS/2 driver, USB keyboard, hub, USB MIDI or FabGL sound engine. Plugging a mouse into an ordinary VGA monitor does not connect it to the Pico. Atari keys arrive over SIO. A DIN keyboard connects to MIDI IN and the instrument to OUT 1. No audio is synthesised by these apps. Atari-local effects remain an Atari application responsibility.

This is a native C implementation of a subset of the [FabGL2 GUI example](https://www.fabglib.org/app__graphical_user_interface.html) for the existing VGA8 display. Its names and event concepts make the examples easier to compare. It has no ESP32, Qt, FabGL or FreeRTOS build dependency and no C++ binary compatibility. It does not provide the full desktop, text editing, combo boxes, window stacking, resize/minimise actions, general timers or the complete widget hierarchy. The theme uses eight physical RGB111 colours. The keyboard shortcuts belong to the application. Existing VGA software retains its original renderer until migrated.

## Standard pattern for new VGA applications

1. Reserve a persistent uiApp in the service state. Claim VGA before uiInit. Pass the packed 640 by 480 surface and the project's 8 by 16 glyph callback. Initialise once per session. Do not put this state on the microcontroller stack.
2. Call uiStartUSB on the mouse member. Include ui_usb.h once after tusb.h. The host uses the TinyUSB copy in Pico SDK 2.3.0. Pump uiPollUSB frequently on the owning core, including long serial transfers. Keep filesystem operations out of callbacks.
3. On repaint, erase the cursor with uiPointer(app,false), set count to zero and register visible controls in paint order. Use stable positive IDs. Hit is x, y, width, height, ID. Forty interactive regions fit in the registry. Last painted wins. Keep text inside its rectangle. The drawing layer clips to the screen. Redraw the pointer with uiPointer(app,true).
4. Drain getNextEvent. Pass each event to uiDispatch. Feed the resulting uiAction to the controller, then repaint if its model changed. Each app owns its model. A slider emits an absolute value on click and drag. A knob emits a relative vertical delta. Wheel actions carry a signed delta. Buttons trigger on a left release inside the original target. A paint box receives local coordinates including out-of-range positions while captured. Clamp these before indexing data. Mouse focus is stored by ID. uiModal clears existing hit targets and capture. Register only the modal controls until dismissal.
5. Handle an Atari key through the same controller and send one PD1 row. The Pico owns VGA, never Atari RAM. The ca65 client modifies local screen memory and the ANTIC display list. Exit must stop transport, release USB and VGA and restore the Atari display.

A minimal slider in a service whose state persists between calls

```c
#include "gui.h"
typedef struct { uiApp app; int gain; } Mixer;

void refresh(Mixer *m) {
    uiApp *g = &m->app;
    uiEvent e;
    uiAction a;
    uiPointer(g, false);
    while (getNextEvent(&g->mouse, &e)) {
        if (uiDispatch(g, e, &a) && a.key == 301)
            m->gain = e.id == UIEVT_MOUSEWHEEL
                    ? uiLimit(m->gain + a.value, 0, 127) : a.value;
    }
    g->count = 0;
    uiSlider(g, (Hit){32, 80, 200, 18, 301}, m->gain, 127, 6);
    uiPointer(g, true);
}
```

Call refresh once after uiInit to register the slider. See ui_demo.h for a complete model, controller and view. gui.h implements uiFrame, uiButton, uiSlider, uiKnob, uiSwitch, uiCheckBox, uiStepper, uiListBox, uiProgressBar, uiLevelBar, uiPaintBox and uiModal. The default skin uses cyan and yellow on black. Avoid clearing the full display on pointer motion. uiPointer restores just 12 by 16 pixels. The Studio views repaint the active page during playback and edits. No second full framebuffer is allocated.

## Mouse schema

[MouseDelta](https://www.fabglib.org/struct_mouse_delta.html) contains signed deltaX, deltaY and deltaZ, overflow flags and buttons. [MouseStatus](https://www.fabglib.org/struct_mouse_status.html) holds absolute X and Y, wheelDelta and the left, middle and right states. USB relative X increases right and Y increases down. The cursor starts at 320,240 and clips to 0–639 and 0–479. Boot reports have signed 8-bit axes and no explicit overflow flags. Basic three-byte reports have no wheel.

| Input | USB bit | params.mouse.changedButton |
|---|---|---|
| Left | 0 | 1 |
| Middle | 2 | 2 |
| Right | 1 | 3 |
| Move or wheel | — | 0 |

ui_mouse.h queues UIEVT_MOUSEMOVE, UIEVT_MOUSEWHEEL, UIEVT_MOUSEBUTTONDOWN and UIEVT_MOUSEBUTTONUP with params.mouse.status. Motion is coalesced between edges. Unplug or overflow emits the Pico extension UIEVT_CANCEL to release capture. The 32-slot ring reserves one slot. Lost counts queue overflows. The USB adapter requests report mode only for a recognised unnumbered four-byte relative X/Y/wheel layout. Other boot mice stay in boot mode. Extra buttons, report IDs and unusual wheel layouts have no generic parser. This follows the [FabGL event convention](https://www.fabglib.org/mouse_8cpp_source.html) and uses [a-h's Pico USB example](https://github.com/a-h/pico_usb_kbd_mouse) as a reference.

## SIO service extension

Use the [PD1 display contract](Display.md) on device $6D, unit 1, command $78, read 64 bytes, timeout 5. AUX1 is ATASCII, 63 for start, 0 for idle, 27 for exit. AUX2 is the base service OR a phase bit. Start with $08, then alternate $00 and $08 on logical calls. Keep the same phase and key on retries. The returned service at offset 3 excludes the phase. Existing DIN and GM endpoints are unchanged.

| Service | Decimal | Initial AUX2 | Application |
|---|---|---|---|
| $F0 | 240 | $F8 | MIDITRAK |
| $F1 | 241 | $F9 | [AXFB01](AXFB01.md) |
| $E6 | 230 | $EE | DESK |
| $E5 | 229 | $ED | VGAGUI |
| $E2 | 226 | $EA | MIDIEDIT |
| $E3 | 227 | $EB | MIDIBEAT |
| $E4 | 228 | $EC | MIDILIVE |

Use sdk/panel.inc with STUDIO defined and PD_SERVICE equal to the base ID. PICO_STUDIO buffer,PD_GUI,63,8 emits a constant request. Python generators use pico_native.studio(a,dst,service,key,toggle). In BASIC initialise with GOSUB 8000 once, set SV=229 and AL=63 then GOSUB 8790. Set AL for each subsequent call, including AL=0 for idle. Check ST=1, PD version 1, service, row and flags before reading the buffer at B. Never send commands from a display interrupt. Read flags at B+5. A dirty session responds to Escape with a warning row. Save with W or press Escape again. Exit flag 4 releases the panel.

Only one Studio session may own the display, DIN and card. Stop players and close file transfers first. A busy acquire may NAK. Unsupported firmware may exit directly to DOS. A missing poll for five seconds during an idle bus releases the session and loses unsaved changes. The demo sends no MIDI. It shares the same exclusive ownership gate. Studio uses 61,008 bytes in the existing 64 KiB player union on the tested build host. The lwIP heap budget changes from 18,000 to 15,952 bytes. Test Wi-Fi transfers again after exiting Studio.

## MIDI and direct SD library

| Action | Key / AUX1 | Result |
|---|---|---|
| New, Files, Save copy | N, Tab (9), W | Open browser, choose an entry with Return (155), save under a new name |
| Transport | Space (32), R, X, L | Play or stop, record, stop, loop |
| Navigation | - = + * or arrows | Up, down, left, right. J and K move a page. In Files use + and * for pages |
| Notes | Return, D, Q / A, < / > | Toggle, delete, lengthen or shorten, reduce or raise velocity |
| Channels | B / C, O / P, M | Previous or next channel, program down or up, mute |
| Undo | U | Swap the current song and its single checkpoint |
| Controllers | 1–8, F / V | Choose a Live control and lower or raise it |

din_io.h centralises UART output and the nonblocking queue drain. din_wire.h and din_serial.inc provide the DIN packet interface and running-status parser. studio_midi.h defines the shared actions and whole-message DIN queue. sequence.h handles bounded delta times, running status, paired note edits and tempo-aware playback data. sd_midi.h owns FatFs handles. Call browse on the mounted volume, select a valid index and load_song into a spare Song. Swap only after decode succeeds. Call save_song with a separate scratch Song and a 13-byte filename buffer. It creates 0:/MIDI as needed, uses FA_CREATE_NEW for EDIT0001.MID through EDIT9999.MID, syncs, closes, reopens and compares every byte. Never write to the mounted card from two hosts. An interrupted write may leave an incomplete new file. Keep originals backed up. Save and attempted load reuse the undo bank.

Use short 8.3 .MID names directly in the physical SD card's MIDI folder. The browser shows 16 entries per page, no subdirectories. The file chooser is separate from D2 inside PICOHD.IMG. Save status is human-readable on VGA and Atari row 20. It is not a general-purpose remote filesystem protocol.

MIDIEDIT follows [MidiEditor's](https://github.com/markusschwenk/midieditor/) piano-roll workflow. Click a cell to select or insert, right-click to remove, drag the velocity lane on the selected pitch. Each page shows 16 pitches and 16 steps. MIDIBEAT toggles 8 RD-6 drum lanes on channel 10 and starts with looping enabled. MIDILIVE maps DIN input to one output channel and offers CC 1, 7, 10, 11, 71, 72, 73 and 74. Actual sound depends on the receiving device. Its sliders start at 64 and do not query hardware. Controls can be recorded while a take is running.

The preview accepts format 0 or 1, 4–32767 PPQN, up to 64 tracks, 16 KiB and 1,536 events including releases and metadata. The grid step is PPQN divided by four rounded down. MIDIBEAT, MIDIEDIT and MIDILIVE keep format 1 track boundaries on save. New grid songs and format 0 imports save as format 0. Event encoding and individual track end times may change. Metadata and SysEx are retained as events. SysEx is never played. Recording captures DIN channel messages from tick zero at 120 BPM without backing playback. Start a new take for files with tempo events. A full event store can cut off a take. Stop and check the result before saving. This preview has no multitrack mixer, general event inspector, MIDI clock sync, device patch librarian or full desktop sequencer.
