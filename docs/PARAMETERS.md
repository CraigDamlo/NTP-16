# Parameter reference

24 parameters. **The order below is permanent**: it is how the MPC saves projects and presets, so new parameters are only
ever appended at the end.

| # | Parameter | Page / column | Range | Default | What it does |
|---|---|---|---|---|---|
| 0 | Volume | FLOW 4 (nozzle) | −40 to +6 dB | −6 dB | Output level (smoothed over 10 ms) |
| 1 | Voices | FLOW 2 (pump) | 1 to 16 | 8 | Oscillator slots per note. Each slot is a saw and a pulse |
| 2 | Layout | FLOW 2 | Unison, Octaves, Fifths | Unison | How slots are spaced in pitch (see below) |
| 3 | Octaves | FLOW 2 | 1 to 6 | 3 | Range of the Octaves / Fifths layout |
| 4 | Notes | FLOW 2 | 1 to 8 | 4 | Maximum simultaneous notes; the oldest is stolen. 1 = mono |
| 5 | Coarse | FLOW 1 (tank) | −36 to +36 st | 0 | Tuning in semitones |
| 6 | Fine | FLOW 1 | −100 to +100 ct | 0 | Tuning in cents |
| 7 | Wave | FLOW 1 | 0 to 100% | 0% | Blend from saw (0%) to pulse (100%) |
| 8 | PWM | FLOW 1 | 5 to 95% | 50% | Pulse width. Audible when Wave > 0 |
| 9 | Spread | FLOW 3 (reactor) | 0 to 100% | 30% | Detune width across slots; 100% = ±40 cents at the outermost slots |
| 10 | Spread Mode | FLOW 3 | Even, Random | Even | Even = symmetric ladder; Random = fixed random offsets per slot |
| 11 | Drift | FLOW 3 | 0 to 100% | 15% | Slow random pitch wander per slot; 100% = up to ±20 cents |
| 12 | Drive | FLOW 4 | 0 to 100% | 0% | tanh saturation on the output (level-compensated) |
| 13 | Width | FLOW 4 | 0 to 100% | 50% | Stereo spread of the slots; 0% = mono |
| 14 | Bend | FLOW 4 | 0 to 24 st | 2 | Pitch-bend range |
| 15 | Sync Mode | CONTROL 1 (drums) | Free, Note, Loop | Note | Free = random start phases; Note = reset on note-on; Loop = reset repeatedly |
| 16 | Sync Rate | CONTROL 1 | 0.05 to 20 Hz (log) | 1 Hz | Reset rate in Loop mode |
| 17 | Sync Skew | CONTROL 1 | 0 to 100% | 0% | Phase fan-out at each reset: 0% aligned, 100% spread evenly across slots |
| 18 | FM Depth | CONTROL 2 (loop) | 0 to 100% | 0% | Amount of per-note FM; 100% = ±50% frequency deviation |
| 19 | FM Ratio | CONTROL 2 | 0.25 to 8 (log) | 1.0x | Modulator frequency as a multiple of the note frequency |
| 20 | Attack | CONTROL 3 (start) | 1 to 5000 ms (log) | 5 ms | Envelope attack |
| 21 | Decay | CONTROL 3 | 1 to 5000 ms (log) | 300 ms | Envelope decay |
| 22 | Sustain | CONTROL 3 | 0 to 100% | 80% | Envelope sustain level |
| 23 | Release | CONTROL 3 | 1 to 5000 ms (log) | 250 ms | Envelope release |

## Layout details

- **Unison:** every slot at the note's pitch (detune and drift still apply).
- **Octaves:** slot *k* is offset by `12 × ((k mod Octaves) − Octaves div 2)` semitones. With Octaves = 3 that cycles
  −12, 0, +12. With Octaves = 6 it covers −36 to +24.
- **Fifths:** slot *k* takes the interval from `0, 7, 12, 19, 24, 31, 36, 43, 48, 55, 60, 67` at index
  `k mod (Octaves × 2)`, shifted down by `12 × (Octaves div 2)` semitones.

## MIDI

Note on/off with velocity, pitch bend, sustain pedal (CC 64), all notes off. Not implemented: mod wheel, aftertouch, glide.
