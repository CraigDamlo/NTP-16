# Parameter reference

50 parameters. **The order below is permanent**: it is how the MPC saves projects and presets, so new parameters are only
ever appended at the end.

| # | Parameter | Page / column | Range | Default | What it does |
|---|---|---|---|---|---|
| 0 | Volume | FLOW 4 (Output) | −40 to +6 dB | −3 dB | Output level (smoothed over 10 ms) |
| 1 | Voices | FLOW 2 (Stack) | 1 to 16 | 8 | Oscillator slots per note. Each slot is one oscillator that morphs through four shapes |
| 2 | Layout | FLOW 2 | Unison, Octaves, Fifths | Unison | How slots are spaced in pitch (see below) |
| 3 | Octaves | FLOW 2 | 1 to 6 | 3 | Range of the Octaves / Fifths layout |
| 4 | Notes | FLOW 2 | 1 to 8 | 4 | Maximum simultaneous notes; each note is scaled by 1/√Notes, so a chord keeps its headroom. At the limit the oldest releasing note is stolen first (then the oldest held one) and fades out over 4 ms. 1 = mono |
| 5 | Coarse | FLOW 1 (Oscillator) | −36 to +36 st | 0 | Tuning in semitones |
| 6 | Fine | FLOW 1 | −100 to +100 ct | 0 | Tuning in cents |
| 7 | Wave | FLOW 1 | 0 to 100% | 66.7% (Saw) | Wave shape: Sine (0%), Triangle (33%), Saw (67%), Pulse (100%), crossfading in between, with sticky stops |
| 8 | PWM | FLOW 1 | 5 to 95% | 50% | Pulse width. Audible only in the pulse zone (Wave above the Saw stop) |
| 9 | Spread | FLOW 3 (Detune) | 0 to 100% | 30% | Detune width across slots; 100% = ±40 cents at the outermost slots |
| 10 | Spread Mode | FLOW 3 | Even, Random | Even | Even = symmetric ladder; Random = fixed random offsets per slot |
| 11 | Drift | FLOW 3 | 0 to 100% | 15% | Slow random pitch wander per slot; 100% = up to ±20 cents |
| 12 | Drive | FLOW 4 | 0 to 100% | 0% | tanh saturation on the output (level-compensated) |
| 13 | Width | FLOW 4 | 0 to 100% | 50% | Stereo spread of the slots; 0% = mono |
| 14 | Bend | FLOW 4 | 0 to 24 st | 2 | Pitch-bend range |
| 15 | Sync Mode | CONTROL 1 (Phase Sync) | Free, Note, Loop | Note | Free = random start phases; Note = reset on note-on; Loop = reset repeatedly |
| 16 | Sync Rate | CONTROL 1 | 0.05 to 20 Hz (log) | 1 Hz | Reset rate in Loop mode |
| 17 | Sync Skew | CONTROL 1 | 0 to 100% | 0% | Phase fan-out at each reset: 0% aligned, 100% spread evenly across slots |
| 18 | FM Depth | CONTROL 2 (Auxiliary) | 0 to 100% | 0% | Amount of per-note FM; 100% = ±50% frequency deviation |
| 19 | FM Ratio | CONTROL 2 | 0.25 to 8 (log) | 1.0x | Modulator frequency as a multiple of the note frequency |
| 20 | Attack | ENVELOPE 1 | 1 to 5000 ms (log) | 5 ms | Time to rise from the current level to full level |
| 21 | Decay | ENVELOPE 1 | 1 to 5000 ms (log) | 300 ms | Time to fall from full level to the Sustain level |
| 22 | Sustain | ENVELOPE 1 | 0 to 100% | 80% | Level held while the key is down |
| 23 | Release | ENVELOPE 1 | 1 to 5000 ms (log) | 250 ms | Time to fall from the level at note-off to silence |
| 24 | Atk Curve | ENVELOPE 2 | -100 to +100% | +30% | Attack shape: 0 straight, + fast then slow, - slow then fast |
| 25 | Dec Curve | ENVELOPE 2 | -100 to +100% | +60% | Decay shape (same scale) |
| 26 | Rel Curve | ENVELOPE 2 | -100 to +100% | +60% | Release shape (same scale) |
| 27 | Sub Level | CONTROL 2 | 0 to 100% | 0% | Level of the sub oscillator (a sine, one note per voice) |
| 28 | Sub Octave | CONTROL 2 | -1 Oct, -2 Oct | -1 Oct | How far below the note the sub sits |
| 29 | Wheel Dest | CONTROL 3 (Controllers) | Off, Pitch, Wave, PWM, Spread, FM Depth, Drive, Sub Level, Width, Volume, LFO Depth | Off | What the mod wheel moves |
| 30 | Wheel Amount | CONTROL 3 | -100 to +100% | 0% | How far, and which way |
| 31 | Touch Dest | CONTROL 3 | same list | Off | What aftertouch moves |
| 32 | Touch Amount | CONTROL 3 | -100 to +100% | 0% | How far, and which way |
| 33 | LFO1 Dest | LFO 1 | Off, Pitch, Wave, PWM, Spread, FM Depth, Drive, Sub Level, Width, Volume | Off | What LFO 1 moves |
| 34 | LFO1 Shape | LFO 1 | Sine, Tri, Saw, Sqr | Sine | Waveform |
| 35 | LFO1 Speed | LFO 1 | 0.05 to 20 Hz (log); 4 bar to 1/32 in tempo modes | 2 Hz (1/4) | Rate |
| 36 | LFO1 Depth | LFO 1 | −100 to +100% | 0% | How far, and which way |
| 37 | LFO2 Dest | LFO 2 | Off, Pitch, Wave, PWM, Spread, FM Depth, Drive, Sub Level, Width, Volume | Off | What LFO 2 moves |
| 38 | LFO2 Shape | LFO 2 | Sine, Tri, Saw, Sqr | Sine | Waveform |
| 39 | LFO2 Speed | LFO 2 | 0.05 to 20 Hz (log); 4 bar to 1/32 in tempo modes | 2 Hz (1/4) | Rate |
| 40 | LFO2 Depth | LFO 2 | −100 to +100% | 0% | How far, and which way |
| 41 | LFO3 Dest | LFO 3 | Off, Pitch, Wave, PWM, Spread, FM Depth, Drive, Sub Level, Width, Volume | Off | What LFO 3 moves |
| 42 | LFO3 Shape | LFO 3 | Sine, Tri, Saw, Sqr | Sine | Waveform |
| 43 | LFO3 Speed | LFO 3 | 0.05 to 20 Hz (log); 4 bar to 1/32 in tempo modes | 2 Hz (1/4) | Rate |
| 44 | LFO3 Depth | LFO 3 | −100 to +100% | 0% | How far, and which way |
| 45 | LFO4 Dest | LFO 4 | Off, Pitch, Wave, PWM, Spread, FM Depth, Drive, Sub Level, Width, Volume | Off | What LFO 4 moves |
| 46 | LFO4 Shape | LFO 4 | Sine, Tri, Saw, Sqr | Sine | Waveform |
| 47 | LFO4 Speed | LFO 4 | 0.05 to 20 Hz (log); 4 bar to 1/32 in tempo modes | 2 Hz (1/4) | Rate |
| 48 | LFO4 Depth | LFO 4 | −100 to +100% | 0% | How far, and which way |
| 49 | LFO Mode | CONTROL 1 (Phase Sync) | Free, Note, Sync, S+N | Free | Speed in Hz or note lengths; restart on each note or not |

## Controller details

With depth *d* (Amount, -1 to +1) and controller value *l* (0 to 1), the destination gets: Pitch `12 × d × l` semitones; PWM
`0.45 × d × l` added to the pulse width; Wave, Spread, FM Depth, Drive, Sub Level and Width `d × l` of the knob's whole range,
added to its position. Results stay within the knob's range. Volume is multiplied by `1 + 0.5 × (d × l − |d|)`.

## Wave details

The knob has four stops, evenly spaced: **Sine 0%, Triangle 33.3%, Saw 66.7%, Pulse 100%**.

- Around each stop (about ±4% of the knob) the shape is pure: that is the detent.
- Between stops the two neighbouring shapes crossfade along a smooth curve. Only those two are ever computed.
- The readout shows the shape name on a stop, and `A>B n` between two (for example `Saw>Pls 40`: 40% of the way from saw to
  pulse). Short names are Sin, Tri, Saw, Pls.
- All four pure shapes have the same RMS level as the saw (sine ×0.82; pulse scaled by its width), so the knob changes tone, not
  loudness.
- All shapes start in phase at the bottom of their cycle (except pulse, which starts high), so sine, triangle and saw crossfade
  coherently, and phase sync resets line up.

## Sub details

A single pure sine per note, one octave (-1) or two octaves (-2) below the note.

- It follows the note, **Coarse, Fine and pitch bend**, so it is always the same interval below the stack.
- It ignores **Spread, Drift, FM and Width**: it stays steady and in the centre, which is the point.
- It passes through the envelope, velocity and **Drive**, like the rest of the sound.
- 100% is 0.45 of full scale, about the same level as a lone sine stack slot (measured: within 0.3 dB).
- It restarts at the same point on every note-on, so it lines up with the stack's note-sync phase.
- Because it follows Coarse, do not combine Sub with a very negative Coarse: a -1 octave sub under Coarse -12 sits two octaves
  below the note you play, and may be below hearing on small speakers. Use the sub to go low instead.

## Envelope details

Attack, Decay and Release are real stage durations: each stage ends exactly on time whatever its curve. The curves are
bipolar, with 0% a straight line. See [DESIGN.md](DESIGN.md#envelope) for the maths. Parameters 24 to 26 were appended after
the original 24, as the parameter order is permanent.

## Layout details

- **Unison:** every slot at the note's pitch (detune and drift still apply).
- **Octaves:** slot *k* is offset by `12 × ((k mod Octaves) − Octaves div 2)` semitones. With Octaves = 3 that cycles
  −12, 0, +12. With Octaves = 6 it covers −36 to +24.
- **Fifths:** slot *k* takes the interval from `0, 7, 12, 19, 24, 31, 36, 43, 48, 55, 60, 67` at index
  `k mod (Octaves × 2)`, shifted down by `12 × (Octaves div 2)` semitones.

**LFO Depth (controller destination).** Wheel Dest and Touch Dest also offer LFO Depth, which multiplies all four depths by
`(1 − wheel amount) + wheel amount × wheel + touch amount × pressure`, limited to 0 to 2. A negative wheel amount therefore gives up
to twice the depth with the wheel down. No LFO's resulting depth exceeds 100%.

## MIDI

Note on/off with velocity, pitch bend, sustain pedal (CC 64), all notes off, mod wheel (CC 1), channel pressure, polyphonic pressure (the highest value applies),
reset all controllers (CC 121). Not implemented: glide.
