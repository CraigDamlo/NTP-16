# Changelog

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
