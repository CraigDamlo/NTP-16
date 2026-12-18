# How NTP-16 works

A tour of the engine in `src/NTP16.cpp`, plus the measurements behind the claims in the README.

## Signal flow

```
 note on/off, velocity, bend, CC64
        │
        ▼
 up to 8 notes ──► per note: 16 slots ──► stereo pan per slot ──► × envelope × velocity ──► Σ notes
                      │                                                                    │
                      ├ pitch = note + Coarse + Fine + layout offset + spread + drift       ▼
                      ├ FM: one sine modulator per note scales all slot frequencies       Drive (tanh)
                      └ phase: Free / reset on Note / reset in Loop (with Skew)               │
                                                                                              ▼
                                                                                       Volume ──► out
```

## Oscillator slots

Each note owns 16 phase accumulators (only the first **Voices** are used). A slot turns its phase into one of four shapes
(`src/wave_shapes.h`), chosen and crossfaded by the **Wave** knob:

- **Sine:** `-cos(2πt)` from a 2048-point table with linear interpolation (error about -118 dB). No aliasing.
- **Triangle:** the naive triangle with a two-point **polyBLAMP** correction at its two corners (slope change 8, scaled by
  the kernel's 0.5, so `4·dt·blamp`). The scale was chosen by measuring alias energy: it is the textbook value, and doubling
  it made things measurably worse.
- **Saw:** the naive ramp with a two-point **polyBLEP** correction at the wrap.
- **Pulse:** two polyBLEP corrections (rising and falling edge). The pulse's mean value, `2 × PW − 1`, is subtracted so PWM does
  not shift the DC level.

All start at their minimum at `t = 0` (except pulse), so they crossfade coherently. Phase increments are clamped (0.45
cycles/sample before FM, 0.49 after) to keep the corrections well behaved at very high notes.

### The Wave knob

`mapWave(x)` takes the knob position `x` in 0..1 and returns two neighbouring shapes and a crossfade `mix`. The knob has stops at
0, 1/3, 2/3 and 1. Within 0.12 of a segment (4% of the knob) of a stop, `mix` is exactly 0 or 1: the **detent**. Between, `mix`
follows a smoothstep. Per sample, only shape A is computed at a stop and A and B while crossfading, so the worst-case cost matches
the old saw/pulse blend.

**Level matching.** Every pure shape is scaled to the saw's RMS (0.577): sine ×0.8165, triangle ×1, saw ×1, pulse ×0.577 / (2√(pw(1-pw))),
so sweeping the knob does not change loudness.

**Readout.** The plugin overrides the framework's `formatValue()` to show the shape name on a stop, or `Saw>Pls 40` between two
stops (40 = percent of the way to the second shape; no `%` sign, to fit the 156 px label).

### Slot pitch

Per slot *k*, the frequency ratio is `2^((layoutOffset + cents/100) / 12)` where:

- `layoutOffset` comes from **Layout** (see [PARAMETERS.md](PARAMETERS.md)): 0 for Unison, an octave cycle for Octaves, a
  root/fifth pattern for Fifths.
- `cents = u × Spread × 40 + drift_k × Drift × 20`, with `u` in [−1, 1]: an even ladder `k/(n−1) × 2 − 1` in Even mode, or a
  fixed random value per slot in Random mode.
- `drift_k` is a slow random walk: every 0.4 s each slot picks a new random target in [−1, 1], and the value glides to it
  with a ~0.35 s time constant. Drift is shared by all notes, which keeps it cheap.

The ratios are recomputed once per host block (16 `exp2`) and again if a controller moves Spread within it; pan weights and
gains only when Width or Voices change. Each voice's phase increments are refreshed every 32 samples so pitch bend stays smooth.

### Level and stereo

Each slot is scaled by `0.5 / √Voices`. Slots alternate left/right with growing distance from the centre, scaled by
**Width** and panned equal-power (centre = unity), so Width 0 is mono.

## Phase sync

- **Free:** each note starts with random slot phases (a free-running DCO).
- **Note:** on note-on, slot *k*'s phase is set to `Skew × k / Voices`. Skew 0 aligns every slot.
- **Loop:** as Note, and additionally a per-note timer at **Sync Rate** repeats the reset.

Resets are hard phase jumps and are not band-limited. That is the effect, but it can click on bright settings.

## FM

A sine modulator per note runs at `noteFrequency × FM Ratio`. Every slot's phase increment is multiplied by
`1 + FMDepth × 0.5 × sin`. This is simple proportional FM, not a model of any particular hardware's linear FM.

## Notes, master

- Voice allocation uses the SDK's `VoiceAllocator<8>`. If **Notes** or more voices are active, the oldest is hard-stopped
  before a new note starts.
- One envelope per note (see below), with shared settings, applied after the slots are summed.
- Velocity maps to level `0.25 + 0.75 × velocity/127`.
- Master: `tanh(x × (1 + 4 × Drive)) × 1/(1 + 0.8 × Drive) × Volume`, with Volume smoothed over 10 ms.

## Controllers

`src/modulation.h`. Each source (wheel, pressure) has a depth and a value, and adds into one `Mods` block. Every 32 samples (or
less, at a MIDI event) the engine smooths the controller values (10 ms), adds the `Mods` to the knob positions, renders the
voices and then applies the master stage to that chunk, ramping Drive and the tremolo gain from the previous chunk's values.
Scalings are listed in [PARAMETERS.md](PARAMETERS.md#controller-details).

`tests/mod_test.cpp` checks the scalings, then plays each destination through the real engine and compares it with the same note
made by turning that destination's own knob (Volume is checked by level).

## LFOs

Four global LFOs (`src/lfo.h`), evaluated once per 32-sample chunk, slewed with a 2 ms one-pole and added to the knob positions by
the same `addMod()` the controllers use. All shapes start at 0 (the square starts high) and average zero. Tempo modes take the rate
from the host tempo (120 if none) and the note length from the Speed knob's position. In the Note modes every note-on resets the
phases; the slew keeps the jump from clicking. When LFO Mode crosses between Hz and tempo, the plugin asks the host once to re-read
the display so the Speed readouts update.

## Sub oscillator

One sine per note, from the same 2048-point table as the sine shape. Its phase step is the note's base increment (which includes
Coarse, Fine and pitch bend) times 0.5 or 0.25 for -1 or -2 octaves. It is added equally to both channels before the envelope,
so it ignores Spread, Drift, FM and Width, and then goes through the envelope and Drive with the stack. Its phase restarts at 0
on each note-on. Full level is 0.45 of full scale. Cost: one table lookup per note per sample. Measured on the 128-oscillator
worst case over three runs: 110.9 µs per block without the sub and 111.1 µs with it at 100%, so no measurable difference.

Checked by `tests/sub_test.cpp` through the real engine: at E2 the -1 octave sub measured **41.21 Hz** (target 41.20) and the
-2 octave sub **20.61 Hz** (target 20.60); at 100% the sub is within 0.3 dB of the note; 50% is 6 dB lower; it moves with Coarse;
it does not move with Spread 100% and Drift 100%; and it is identical in both channels at Width 100%.

## Envelope

`src/shaped_env.h`. Four stages with **true durations**, so the graph on the ENVELOPE page is honest:

- **Attack:** from the level at note-on to 1, over *Attack* ms (a retriggered note starts from where the level is, so there is no
  click to zero).
- **Decay:** from 1 to the sustain level, over *Decay* ms.
- **Sustain:** holds the sustain level, following the Sustain control through a 5 ms smoother.
- **Release:** from the level at note-off (even mid-attack) to 0, over *Release* ms.

Each stage's progress `p` runs 0 to 1 linearly in time (in double precision, so stage lengths are exact), and an **eased progress**
`shape(p, c)` sets the level, with `c` the stage's curve in [-1, +1]:

```
c = 0     shape = p                                   straight line
c > 0     shape = (1 - e^(-kp)) / (1 - e^(-k))        fast then slow (analog-style),  k = 9c
c < 0     the mirror image of the above               slow then fast
```

`shape(0) = 0` and `shape(1) = 1` for every `c`, so a stage always ends exactly on time. At `c = 1`, `k = 9`, which leaves
`e^-9`, about -78 dB, at the end of the stage: like an analog RC envelope, but truncated at the stage length.

**Unlike the SDK's stock ADSR.** The framework's ADSR is analog-style, where Decay and Release behave like time constants. Here
times are full stage durations, so a patch voiced on a conventional analog-style envelope will sound different until its
curves are set to match (positive curves approach the analog behaviour). The factory presets are voiced with curves for this
reason.

**The curve direction on the MPC's widget.** The MPC's envelope widget has its own shape handles. This design assumes a handle
value at the middle of its range (0.5 normalised, 0% here) is a straight line, and that higher values bend the same way as
`c > 0`. That is the one thing that can only be checked on hardware; if the drawn curve bends the wrong way, flip the sign in
`shape()`.

`tests/env_test.cpp` checks: exact endpoints and monotonicity for every curve, stage lengths to within a sample (attack, decay and
release), exact peak position, linear midpoints, mid-attack note-off with no jump, retrigger during release with no drop, and a
live Sustain change with no step. `./build.sh test` runs it.

## Parameter and state compatibility

Parameter order is the saved-state contract with the MPC, so it is append-only. The factory sounds are MPC preset files, made from
`presets/presets.json` (by parameter id, listing only values that differ from the defaults) and shown in the MPC's preset browser.

## Measurements

All numbers below are from `./build.sh test` and the SDK host simulator on a desktop-class x86 CPU in a Linux sandbox. They
are **not** MPC measurements.

### CPU

Time to render one 128-frame block (the block period at 44.1 kHz is 2902 µs):

| Scenario | Oscillators | Average | Worst block | Average as % of block |
|---|---|---|---|---|
| 1 note, defaults (8 slots) | 8 | 5.0 µs | 27 µs | 0.2% |
| 4 notes, 16 slots, octave layout | 64 | 25.9 µs | 78 µs | 0.9% |
| 8 notes, 16 slots, saw>pulse crossfade, FM 60%, Loop sync 8 Hz | 128 | 106.8 µs | 288 µs | 3.7% |

Figures vary by roughly ±30% between runs, and the worst blocks are mostly start-up and scheduling noise on a shared machine. The inner loop is scalar C++, not
vectorized, so there is headroom to optimize (the SDK documents NEON for the ARM targets). The 32-bit MPC CPU is roughly a
2013 phone class core per the SDK's documentation, so expect it to be several times slower than this desktop. That is why the
README suggests modest Voices × Notes on 32-bit models until someone measures on hardware.

### Audio quality

- **DC offset:** the mean of every rendered scenario was within ±0.007 of zero.
- **Aliasing at C8** (about 4.2 kHz, the worst case), a single slot, non-harmonic energy relative to the harmonics: **saw -25.5 dB,
  triangle -50 dB, sine -80 dB**. The rendered sine is limited by the measurement chain, not the table. Lower notes are cleaner.
- **Correction benefit** (`tests/wave_test.cpp`, FFT at 3.3 kHz): polyBLEP/polyBLAMP reduce alias energy by 14.6 dB for the saw,
  10.7 dB for the triangle and 16.4 dB for the pulse compared with the naive shapes.
- **Level matching:** every pure shape is within 0.5 dB of the saw's RMS at pulse widths 5%, 20%, 50% and 95%, with DC under 0.01.
- **Host simulator:** the SDK's `host_sim test` passes 19 of 19 checks (load sequence, render, state round-trip, parameter
  sweep, stability) with no warnings.

### Not measured

Anything on real MPC hardware: CPU load, audible aliasing on the device, behaviour under heavy projects, the exact look of
the screens.
