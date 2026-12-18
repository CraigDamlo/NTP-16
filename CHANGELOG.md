# Changelog

## 1.3.3 (2026-12-18)

- Slot dot 16 now lights at 16 voices. On the MPC it was the only dot whose visibility rule was a one-step range (`RangedEnabling` with min = max) and it stayed dark; it now uses `IndexedEnabling`, which says the same thing. The other 15 dots are unchanged (they worked on the MPC)

## 1.3.2 (2026-12-18)

- The first page is now **OSC** (was FLOW). It holds the oscillator, its stack, the detune and the output, so it is named for what it is, like the LFO and ENVELOPE pages. Nothing about the parameters or the Q-Link order changes
- The 16 slot dots on that page now follow the **Voices** knob: only as many as Voices is set to are lit, the rest are dim sockets (`tools/slot_lights.py`, using the MPC's conditional-visibility handle). To do this Voices became a 16-step control on screen (1 to 16), which it already was in practice
- The screen mock (`tools/render_screens.py`) showed the old Volume default; fixed, and it draws the slot dots
- Known: untested on hardware. If the dots stay dark or all lit on the MPC, `tools/slot_lights.py` is the only thing to look at; removing its line from `build.sh` brings back the plain page

## 1.3.1 (2026-12-18)

- Chords no longer drive the output soft clipper hard. Each note is now scaled by 1/sqrt(Notes), so the sum of a chord has headroom (a held four-note chord peaked about 12 dB over the clipper's limit before, about 6 dB now at Notes 4, less at higher Notes). Single notes are quieter at higher Notes settings; Volume now defaults to -3 dB (was -6) to bring chords back to about their old loudness. The mono (Notes 1) factory presets keep their old level with Volume -6
- Stolen notes no longer cut off. When Notes is reached the oldest releasing note goes first (before any held note), and it fades out over 4 ms on a ghost voice instead of stopping dead. Playing a chord during the previous chord's release no longer clicks
- Known: untested on hardware. At Notes 4 a full four-note chord still saturates the clipper a little on its first attack (the notes' phases line up); Notes 6 to 8 keeps it clean

## 1.3.0 (2026-12-17)

- Factory sounds are now MPC preset files (`presets/presets.json`, built into `Presets/*.xpl`), so the MPC shows them in its categorised preset browser (Basic, Bass, Leads, Pads, Strings and Brass) instead of a flat list. The built-in programs are gone: a plugin ships preset files or programs, never both
- Nine new sounds: Idle Core (a playable default with vibrato on the mod wheel; it is the first preset, so it is the sound a new instance starts with), four leads (XE Prime, Jackass Flats, Dumbo, Tory II) and four pads (Timberwind, Pluto Drift, Orion Drive, Nuclear Furnace). Init Core is still the plain parameter defaults
- Known: the preset browser is untested on this MPC with NTP-16; saved projects keep their sound because the state holds the parameter values
- Switch captions (Free / Note / Loop, Unison / Octaves / Fifths, ...) and the LFO Shape pictures are now drawn into the segment button pictures themselves (`tools/bake_captions.py`). On hardware the separate Label / Image layers over the buttons showed blank buttons
- The invisible tap buttons are gone; the segment buttons take the taps
- Confirmed on an MPC: the switches now show their captions and the LFO Shape pictures. The root cause of the blank layers is not known
- No new parameters; parameter order is unchanged

## 1.2.2 (2026-12-17)

- LFO Shape buttons show waveform pictures (sine, triangle, saw, square) instead of text
- Known: untested on hardware

## 1.2.1 (2026-12-16)

Rebuilt with MPC Plugin SDK 1.2 for the MPC OS 3.11 update. No changes to sound or parameters.

- Newer touch-screen skin: larger switch buttons; clears the 1.2 validator's warnings about blank switch captions, captions blocking taps and small controls
- Known: untested on hardware

## 1.2.0 (2026-12-16)

LFOs.

- Four LFOs, shared by all notes, each with Dest, Shape (Sine, Tri, Saw, Sqr), Speed (0.05 to 20 Hz) and a bipolar Depth, on a new **LFO** page
- **LFO Mode** (CONTROL page, PHASE SYNC column): Free, Note (restart on each note), Sync (tempo) and S+N (tempo with restart)
- In the tempo modes Speed picks 4 bar, 2 bar, 1 bar, 1/2, 1/4, 1/8, 1/16 or 1/32 from the host tempo (120 if none is reported). Only the rate follows: the phase is not locked to the song position
- New controller destination **LFO Depth** for Wheel Dest and Touch Dest (0 to 2 times; the result never exceeds 100%)
- 17 new parameters, appended at 33 to 49 (50 in total). All LFOs are Off by default: the 13 audio-harness renders are bit-identical to 1.1.0
- Factory programs: vibrato on Pewee Lead, Spread breathing on Rover Pad, slow Wave drift on Glass Choir
- 1.1.0 projects load their Wheel Dest and Touch Dest unchanged. Recorded automation of those two parameters, if any, may land on a neighbouring destination
- New test: `tests/lfo_test.cpp`; shared test rig in `tests/rig.h`
- Known: untested on hardware, including whether the MPC reports its tempo and redraws the Speed readouts when LFO Mode changes. A preset saved by 1.0 or 1.1 has no LFO settings, so loading it leaves the current LFO settings in place

## 1.1.0 (2026-12-16)

Mod Wheel and Aftertouch.

- Mod wheel (CC 1) and aftertouch (channel or polyphonic) each move one destination: Pitch, Wave, PWM, Spread, FM Depth, Drive, Sub Level, Width or Volume
- Four new parameters, appended at 29 to 32: Wheel Dest, Wheel Amount, Touch Dest, Touch Amount (33 in total). Dest Off and Amount 0 by default: the 13 audio-harness renders are bit-identical to 1.0.0
- CONTROL page: new CONTROLLERS column; logo and name stacked in one column
- Engine: values are updated every 32 samples, and Drive and the Volume tremolo ramp across each step. Controllers are smoothed (10 ms)
- Reset All Controllers (CC 121) clears the wheel and pressure; All Notes Off clears pressure
- New test: `tests/mod_test.cpp`
- Known: untested on hardware, including whether the MPC passes CC 1 and pressure to the plugin

## 1.0.0 (2026-11-30)

First release.

- 16-slot oscillator stack per note, Unison / Octaves / Fifths layouts
- Four wave shapes on one Wave knob: Sine, Triangle, Saw, Pulse (band-limited, level-matched), with sticky stops at each pure shape, a crossfade between, and a readout that names the shape
- Even or random detune spread, drift, stereo width
- Phase sync (Free / Note / Loop) with skew
- Per-note FM, velocity, pitch bend, sustain pedal, drive
- Per-note ADSR with true stage durations and a bipolar curve per stage (Atk / Dec / Rel Curve)
- Sub oscillator: a sine one or two octaves below the note (Sub Level, Sub Octave)
- Up to 8 notes, 9 factory programs, 29 parameters on 3 touch-screen pages (FLOW, CONTROL, ENVELOPE; column Q-Link groups)
- ENVELOPE page with the MPC's native Envelope widget (draggable handles and curve diamonds), untested on hardware
- Flat touch-screen layout in the default Logo Red palette (ten palettes available), with a warning strip along the bottom and the Soap Box Rocket logo on a cream plate
- Sounds-browser tile (270 × 110) shipped at `Plugin Skins/browser_images/soundsmode.png`; optional Default preset from `tile/*.xpl`. Untested on hardware
- Logo and name carved out of the MIT license (brand/, NOTICE.md)
- Built for 32-bit (ARMv7) and 64-bit (AArch64) MPCs; passes the SDK host-simulator checks
- Known: untested on hardware
