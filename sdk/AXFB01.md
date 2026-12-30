# AXFB01 · First-generation Axiom 25 and Yamaha FB-01

Development preview 0.9.15 for the Axiom with **Advanced**, B1–B8 and C14–C21.
Run D2:>MUSIC>AXFB01.COM or open DESK → Synth → AXFB01.
Use the matching firmware and D2 applications from the same branch build.
The archived 0.9.14 firmware lacks this service. Keep your current SD image
and back up any edited Yamaha setup before trying the kit. No PC or DAW is
required during performance.

## First sound

1. Connect Axiom DIN OUT → Pico DIN IN and Pico DIN OUT 1 → FB-01 IN.
   Monitor the Yamaha audio outputs. Leave the Yamaha OUT and THRU disconnected.
   Its OUT does not provide a copy of all the keyboard traffic. No return
   link is used. Leave the Axiom MIDI plug symbol off. Advanced then MIDI Out
   toggles USB-to-DIN mode if needed.
2. Set the Axiom keys to channel 1 (Recall and Program together, then +/−).
   Set the Yamaha system channel to 1, instrument 1 to receive channel 1,
   with notes allocated. Use instrument n on channel n for the other parts.
3. Play a key. Check Last pitch on VGA, then the sound. Try B4 for level.
   If the key works but B4 does not, check the CC mapping and Yamaha system
   channel. No readback is available. A dash means no value has been sent.
   The Axiom LCD shows local controller information. No external text-write
   command is documented in the first-generation guide. Read the current
   page, target and scaled value on VGA or the Atari panel.
4. **Optional kit** — while stopped, press G twice or Kit then Confirm.
   This changes the Yamaha's active configuration, including the keyboard
   sound. It does not issue a Store command. Wait for the burst to finish.
   This preview cannot restore your previous edits. Recall your saved
   configuration on the module afterwards. No kit is sent at startup.

## Teach the existing preset first

Try an absolute CC preset such as factory 17 if still present. Press T,
turn each prompted knob once, press the six prompted transport buttons,
then strike C14 through C21. T cancels without changing the previous map.
The app needs 14 distinct channel/CC pairs and eight distinct channel/note
pairs. Duplicate input is ignored. Use momentary buttons that release to
zero. If the prompt stalls on an MMC button, use the manual map below.
Learn lasts until exit. Keep pad notes separate from key notes. Avoid
reassigning the modulation wheel and sustain pedal to learned CCs.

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

Loop toggles repetition. Rewind and forward change pages. Stop silences
the outputs. Play starts or stops. Record starts a take. Standard MMC
Stop, Play, Fast Forward, Rewind and Record Strobe are also recognised
outside Learn. Program changes on channel 1 choose a voice modulo 48 in
the current bank. Use Program and +/− for this. Use B1 on Perform to
select an instrument. Release sustain before changing parts.

| Page | B1 through B4 | B5 through B8 |
|---|---|---|
| Perform | Part, bank, voice, level | Pan, detune, octave, bend range |
| Instrument | Low key, high key, mono, portamento | PM source, LFO enable, bend range, level |
| Modulation | LFO speed, AM depth, PM depth, waveform | Load LFO, sync, AM sensitivity, PM sensitivity |
| FM voice | Operator 1–4 total levels | Operator mask, transpose, pan, level |

Higher TL attenuates the operator. Mask 15 enables all four. The first
movement sends the absolute knob setting. On Atari use B/C for parts, J/K
for pages, O/P for voices, 1–8 and < or > for adjustment. Changes to
operators and instrument settings are live. Unknown packed voice fields
are left alone. No library dumps, RAM writes, configuration recall,
automated patch capture or remote LCD strings are implemented.

### Kit and recording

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

N starts a new song. R records from tick zero at 120 BPM, X stops, Space
plays, L loops, W saves a new verified SMF under /MIDI on SD. Tab opens
the file browser. Record merges into existing events without playing the
backing. Use a new song for a fresh take. The 1,536-event limit includes
releases. Record captures routed notes and performance messages. Editor
SysEx, transport controls and kit setup are excluded. Recreate the same
Yamaha setup before replay. Escape twice discards unsaved song changes.

## Implementation and checks

PD1 uses service $F0 (240), first AUX2 $F8. Follow the same ownership,
64-byte reply, alternating phase, failure, timeout and exit rules as
[VGA Studio](VGA-GUI.md). Use PD_FB in ca65, or SV=240 with BASIC 8790.
Activity bytes 48–55 represent channels 1–8. The service owns DIN,
VGA and SD exclusively. Run bash tests/run.sh and the normal build.sh
pipeline. Host tests use simulated UART and SD. Verify SysEx timing,
voice allocation, pad decay and controller messages on real hardware
before relying on the preview.

References: M-Audio Axiom Line User Guide §§3.5–3.8, 4.1 and appendices,
Yamaha FB-01 Service Manual receive format 2 and lists 1, 5 and 6,
[Yamaha owner's manual, factory voice table](https://www.opl3.com/wp-content/uploads/2018/11/FB01E.pdf).
