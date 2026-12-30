# AXFB01 · First-generation Axiom 25 and Yamaha FB-01

Live preview 0.9.18 for the Axiom with **Advanced**, B1–B8 and C14–C21.
Run D2:>MUSIC>AXFB01.COM or open DESK → Synth → AXFB01.
Use the matching firmware and D2 applications from the same branch build.
The archived 0.9.16 firmware lacks this service. Keep your current SD image
and back up any edited Yamaha setup before trying the kit. No PC or DAW is
required during performance.

## Before opening AXFB01

**Save unsaved Yamaha edits first.** Each launch sends sustain off and all
notes off, then changes the active configuration. It reallocates all eight
voices. No Yamaha Store command is sent. Exit stops notes and leaves that
setup active. Recall your saved configuration to restore it.

1. Connect Axiom DIN OUT → Pico DIN IN and Pico DIN OUT 1 → FB-01 IN.
   Monitor the Yamaha audio outputs. Leave Yamaha OUT and THRU disconnected.
   Leave the Axiom MIDI plug symbol off. Advanced then MIDI Out toggles
   USB-to-DIN mode if needed.
2. Set the Axiom keys to channel 1 (Recall and Program together, then +/−).
   Set Yamaha system channel 1. Power up the module before launching.
3. Start AXFB01. The Perform page opens on part 1. Wait a second before
   playing. The keyboard has four notes and the pads share four more.
   To resend after switching on the module late, press G twice.
4. Play a key. Try B4 for level and tap the pads. The display shows commands
   sent, with dashes for unknown values. There is no Yamaha readback.

## Automatic startup and one-time learning

The Pico applies the control mapping to incoming MIDI. The first-generation
Axiom guide §3.2.2 says a memory dump rewrites all 20 slots and leaves the
active controls unchanged until recall. AXFB01 therefore sends no dump.
The keyboard retains its own preset and LCD. Function names and scaled values
appear on VGA. Use the same Axiom preset between sessions.

If your controls match the default map below, no learning is needed.
Otherwise choose an absolute CC preset (try factory 17 if available).
Press T or Learn once. Follow the prompts for B1–B8, the six transport
buttons and C14–C21. Turn just one knob at a time. Use distinct CCs for
knobs, momentary CC or MMC for transport, and note or momentary CC pads.
Keep pad notes separate from keys and reserve the wheel and pedal CCs.
T cancels. Wait for Mapping saved and verified before exiting.

The Pico alternates AXFB01A.CFG and AXFB01B.CFG in the SD root and checks
each completed save. The newest valid map loads automatically. If neither
file is valid it uses the default map. A failed save leaves the new map in
RAM for this session. The profile stores assignments only. Launch always
starts with the Perform page and the standard kit below.

### Manual map

Select a physical control, press Advanced, then Ctrl Assign, enter the
assignment and press Enter. For each Data or Chan Assign setting use
Advanced and the corresponding marked key, digits and Enter. Use a spare
preset with Advanced → Store and the slot number. Do not factory reset.

| Physical control | Assignment | Channel |
|---|---|---|
| B1–B4 lower, B5–B8 upper | Ordinary absolute CC 16–23 in order, 0–127 | 1 |
| Loop, rewind, forward, stop, play, record | 146, Data 1 = CC 80–85 respectively, Data 2 = 0, Data 3 = 127 | 1 |
| C14–C17 lower, C18–C21 upper | 147, Data 1 = note 36–43 respectively, velocity lock off | 10 |
| A9, A10, sustain, pressure | Pitch bend, modulation CC 1, CC 64, channel pressure | 1 |

## Live controls

AXFB01 has no transport, song browser, recording or editor. The six
buttons beneath the knobs follow the six VGA buttons from left to right.

- Loop switches between Perform and Pad mixer.
- Rewind and forward step through the current bank's 48 voices.
- Stop sends sustain off and all notes off.
- Play and the red button select the previous and next active part.
  Release sustain first. The keys follow that part. The pads stay routed
  to channels 2–5. Use part 1 for normal four-note keyboard playing.

On Perform, B1–B4 control part, bank, voice and level. B5–B8 control
pan, detune, octave and bend range. On Pad mixer, B1–B4 control levels
and B5–B8 control pans for the four percussion parts in pad order.
A new movement sends the absolute knob setting. Program changes on
channel 1 select a voice modulo 48. On the Atari use K to switch pages,
B/C for parts, O/P for voices, 1–8 to select a knob, < or > to adjust
it, X for panic and Escape to return to DOS.

## Screen demonstration

1. Leave the FB-01 on instrument 1. Press VOICE SELECT until the voice
   name and number are visible. Turn B4 on Perform and pause.
2. VGA shows the transmitted control value. Experimental LCD feedback
   uses the seven-character voice name in the temporary instrument 1
   buffer. A level of 96 sends "1VOL 96". The first digit identifies
   the affected part. The module may need a manual display refresh.
   This does not switch the Yamaha panel to another menu or read back
   values. The name replaces the working name. Avoid storing it as a patch.
3. Press Y to suspend these messages. Recall the original voice on the
   module to restore its name. The Axiom LCD retains its normal functions.
4. Play a chord and tap each pad. The Atari shows velocity peaks on the
   outgoing MIDI channels. Each bar decays after the attack. These are
   MIDI events observed by the Pico, not audio levels or Yamaha replies.

The name is sent after 90 ms without a new parameter change, one character
per available interval of at least 6 ms, behind queued performance MIDI.
A later change supersedes pending text. Verify physical display behaviour
on your module before relying on the labels.

### Percussion kit

| Low / high pad | Output channel | Bank / voice |
|---|---|---|
| C14 / C18 | 2 | 6 / 42 ElectDr |
| C15 / C19 | 3 | 3 / 43 SnareDr |
| C16 / C20 | 4 | 3 / 45 Tom Tom |
| C17 / C21 | 5 | 3 / 44 RD Cymb |

Each pair plays notes 48 and 60 on one monophonic part. The kit assigns
four notes to part 1 (bank 3 voice 1), one each to 2–5 and none to 6–8.
The pad route always operates. With an external setup the actual sounds
depend on that setup. The kit does not normalise every pre-existing
setting such as transpose, mono or detune.

## Implementation and checks

PD1 uses service $F1 (241), first AUX2 $F9. Follow the same ownership,
64-byte reply, alternating phase, failure, timeout and exit rules as
[VGA Studio](VGA-GUI.md). Use PD_FB in ca65, or SV=241 with BASIC 8790.
Activity bytes 48–63 represent channels 1–16. The service owns DIN,
VGA and SD exclusively. Run bash tests/run.sh and the normal build.sh
pipeline. Host tests use simulated UART and SD. Verify SysEx timing,
voice allocation, pad decay and controller messages on real hardware
before relying on the preview.

References: M-Audio Axiom Line User Guide §§3.5–3.8, 4.1 and appendices,
Yamaha FB-01 Service Manual receive format 2 and lists 1, 5 and 6,
[Yamaha owner's manual, factory voice table](https://www.opl3.com/wp-content/uploads/2018/11/FB01E.pdf).
