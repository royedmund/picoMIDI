# Axiom 25 and Roland Sound Canvas live performance

Use **MIDILIVE.COM** with firmware built from this revision. The mode runs on the Pico. The stock 0.9.16 firmware does not contain it. No Atari client change or new service is required.

1. With volume low, connect Axiom 25 DIN OUT to MidiMuso IN, then OUT 1 to SC-55 rear IN 1. Monitor the Roland audio. Leave OUT 2 disconnected since it mirrors OUT 1. Leave the USB mouse and VGA connected.
2. Enable the SC-55 melodic part on channel 1 and rhythm part on channel 10. Use the standard drum kit. The application does not reset the module or change the rhythm assignment.
3. Start D2:>MUSIC>MIDILIVE.COM and press Z or click **Z Axiom SC-55** before playing. Start from a stopped, unedited session. Entry releases held notes and sustain on all channels, selects program 1 in the current bank and applies the mix below. Exit does not restore previous Roland values.
4. Play the keys. Channel 3 works as well as 1. Use one keyboard zone. Notes outside channel 10 go to channel 1 unless assigned to a pad. Pitch bend, sustain, modulation and program changes follow the keyboard. Pads send velocity and releases on channel 10. Transport and recording are disabled in this mode.

| Knob | Incoming absolute CC | Destination | Initial value | Pad | Default input on channel 10 | Standard kit output |
|---|---|---|---|---|---|---|
| B1 | 16 | Keys volume CC7 | 96 | C14 | 36 | 36 Kick |
| B2 | 17 | Keys pan CC10 | 64 | C15 | 37 | 38 Snare |
| B3 | 18 | Keys modulation CC1 | 0 | C16 | 38 | 39 Clap |
| B4 | 19 | Keys expression CC11 | 127 | C17 | 39 | 42 Closed hi-hat |
| B5 | 20 | Keys reverb CC91 | 40 | C18 | 40 | 45 Low tom |
| B6 | 21 | Keys chorus CC93 | 0 | C19 | 41 | 48 High tom |
| B7 | 22 | Kit volume CC7 | 96 | C20 | 42 | 46 Open hi-hat |
| B8 | 23 | Kit reverb CC91 | 32 | C21 | 43 | 49 Crash |

## Learn the controller once

Press **T** and turn B1 through B8 in the order prompted on VGA. Use distinct absolute CCs 0–119 excluding sustain CC64. Use a preset with absolute values, as relative encoder messages are not decoded. Strike C14–C21 in order using distinct notes or momentary CCs. Avoid sharing keyboard notes on the same channel. Leave transport buttons alone. Press T again to cancel before completion.

The default knobs accept any channel. Learned controls match the exact source channel and number. Wait for save verification. The SD root files AXSC55A.CFG and AXSC55B.CFG alternate independently of AXFB01. A failed save leaves the learned map active for the session. Only mappings persist.

## Bench check

Drag VGA knobs vertically or use the wheel. Atari 1–8 select a knob and < or > adjusts it. O/P select the previous or next program. Click pads or use ASDF and GHJK to audition the lower and upper rows. X releases sustain and notes. Esc exits to DOS. Watch the Atari meters on channels 1 and 10. Check sustained chords, each pad and physical knob, then restart and verify the saved assignments. Physical acceptance is pending.
