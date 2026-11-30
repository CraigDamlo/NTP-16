# How NTP-16 works

A tour of the engine in `src/NTP16.cpp`, plus the measurements behind the claims in the README.

## Signal flow

```
 note on/off, velocity, bend, CC64
        │
        ▼
 up to 8 notes ──► per note: 16 slots ──► stereo pan per slot ──► × ADSR × velocity ──► Σ notes
                      │                                                                    │
                      ├ pitch = note + Coarse + Fine + layout offset + spread + drift       ▼
                      ├ FM: one sine modulator per note scales all slot frequencies       Drive (tanh)
                      └ phase: Free / reset on Note / reset in Loop (with Skew)               │
                                                                                              ▼
                                                                                       Volume ──► out
```

## Oscillator slots

Each note owns 16 phase accumulators (only the first **Voices** are used). A slot produces a **saw** and a **pulse** from
the same phase, band-limited with a two-point **PolyBLEP** correction at each discontinuity (the saw's wrap, and the
pulse's rising and falling edges). The two are blended by **Wave**. The pulse's mean value, `2 × PW − 1`, is subtracted so
PWM does not shift the DC level. Phase increments are clamped (0.45 cycles/sample before FM, 0.49 after) to keep the
correction well behaved at very high notes.

### Slot pitch

Per slot *k*, the frequency ratio is `2^((layoutOffset + cents/100) / 12)` where:

- `layoutOffset` comes from **Layout** (see [PARAMETERS.md](PARAMETERS.md)): 0 for Unison, an octave cycle for Octaves, a
  root/fifth pattern for Fifths.
- `cents = u × Spread × 40 + drift_k × Drift × 20`, with `u` in [−1, 1]: an even ladder `k/(n−1) × 2 − 1` in Even mode, or a
  fixed random value per slot in Random mode.
- `drift_k` is a slow random walk: every 0.4 s each slot picks a new random target in [−1, 1], and the value glides to it
  with a ~0.35 s time constant. Drift is shared by all notes, which keeps it cheap.

The ratios, pan weights and gains are recomputed once per host block (16 `exp2`, 16 `cos`/`sin`), and each voice's
phase increments are refreshed every 32 samples so pitch bend stays smooth.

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

## Notes, envelopes, master

- Voice allocation uses the SDK's `VoiceAllocator<8>`. If **Notes** or more voices are active, the oldest is hard-stopped
  before a new note starts.
- One ADSR per note, shared settings, applied after the slots are summed.
- Velocity maps to level `0.25 + 0.75 × velocity/127`.
- Master: `tanh(x × (1 + 4 × Drive)) × 1/(1 + 0.8 × Drive) × Volume`, with Volume smoothed over 10 ms.

## Parameter and state compatibility

Parameter order is the saved-state contract with the MPC, so it is append-only. The factory programs are built in code
(`addProgram`) and appear in the plugin's preset selector.

## Measurements

All numbers below are from `./build.sh test` and the SDK host simulator on a desktop-class x86 CPU in a Linux sandbox. They
are **not** MPC measurements.

### CPU

Time to render one 128-frame block (the block period at 44.1 kHz is 2902 µs):

| Scenario | Oscillators | Average | Worst block | Average as % of block |
|---|---|---|---|---|
| 1 note, defaults (8 slots) | 8 | 7.4 µs | 67.5 µs | 0.3% |
| 4 notes, 16 slots, octave layout | 64 | 33.3 µs | 110.8 µs | 1.1% |
| 8 notes, 16 slots, pulse blend, FM 60%, Loop sync 8 Hz | 128 | 106.4 µs | 199.6 µs | 3.7% |

Figures vary by roughly ±20% between runs, and the worst blocks are mostly start-up and scheduling noise on a shared machine. The inner loop is scalar C++, not
vectorized, so there is headroom to optimize (the SDK documents NEON for the ARM targets). The 32-bit MPC CPU is roughly a
2013 phone class core per the SDK's documentation, so expect it to be several times slower than this desktop. That is why the
README suggests modest Voices × Notes on 32-bit models until someone measures on hardware.

### Audio quality

- **DC offset:** the mean of every rendered scenario was within ±0.007 of zero.
- **Aliasing:** a single saw slot at C8 (about 4.2 kHz, the worst case for aliasing) measured about 25 dB between energy at
  harmonics and everything else (aliases, plus leakage in the measurement). Lower notes are cleaner.
- **Host simulator:** the SDK's `host_sim test` passes 19 of 19 checks (load sequence, render, state round-trip, parameter
  sweep, stability) with no warnings.

### Not measured

Anything on real MPC hardware: CPU load, audible aliasing on the device, behaviour under heavy projects, the exact look of
the screens.
