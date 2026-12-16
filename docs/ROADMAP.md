# Roadmap

Written so that any working session can pick the project up from this file, without the earlier conversation.

## Where things stand: 1.1.0 (next: 1.2.0)

What is in the repository today, built and verified (SDK simulator 19 of 19, SDK validator, envelope / wave / sub / controller tests):
16-slot oscillator stack with four wave shapes on one Wave knob, sub oscillator, per-note ADSR with per-stage curves, phase sync, FM,
mod wheel and aftertouch with a destination and amount each, three touch-screen pages (FLOW, CONTROL, ENVELOPE), flat UI with a
warning strip, Soap Box Rocket logo plate, Sounds-browser tile.
33 parameters (indices 0 to 32). **Untested on MPC hardware.** Parameter order is permanent: new parameters are only ever appended.

## Release 1.1.0: Mod Wheel and Aftertouch (shipped 2026-12-16)

Details in `CHANGELOG.md`. What 1.2 builds on:

- `src/modulation.h`: `ntp::Dest`, `Mods` and `addMod(mods, dest, depth, value)`. An LFO is one more source, with value -1 to 1.
  Volume's formula already works for that. LFO Depth is appended to `Dest` and to the choice list in `NTP16.cpp`.
- `applyModulation(n)` runs once per chunk, before the voices; `applyMaster()` after them.
- `tests/mod_test.cpp` has a `Rig` helper that sends MIDI mid-stream.

## Release 1.2.0: LFOs

- **LFO page (4th page, "LFO"):** four columns, one per LFO: Dest, Speed, Shape, Depth. Dest is a stepped knob with the menu overlay; Shape is a 4-way
  switch (Sine, Tri, Saw, Sqr); Depth is bipolar. Parameter names are `LFO1 Dest` ... `LFO4 Depth` (the cell label is the parameter name, so each must be unique).
- **Parameters (append from 33):** 16 LFO parameters, then `LFO Mode`. Decision pending: one 4-way switch (Free, Note, Tempo, Tempo+Note) in the free cell
  of the PHASE SYNC column, because the CONTROL page has no spare cells for separate Sync and Restart switches.
- **Tempo sync:** with a Tempo mode, the Speed knob picks a note length (4 bar, 2 bar, 1 bar, 1/2, 1/4, 1/8, 1/16, 1/32) and its readout shows the name.
  Host tempo comes from `ctx.transport.tempoValid` / `.bpm`; falls back to 120. The SDK cannot show two controls in one cell, hence no separate division knob.
- **Controllers:** add "LFO Depth" as a controller destination, so the wheel or aftertouch can scale all four LFO depths.
- **Factory programs:** a little LFO in a few (vibrato on Pewee Lead, Spread breathing on Rover Pad, slow Wave drift on Glass Choir).
- **Done when:** same checklist as 1.1, plus LFO tests (shapes, tempo maths, restart, tempo through the engine); version 1.2.0.

## Design notes worth keeping (all verified against the SDK or by test)

**Scalings** (depth d from -1 to +1, LFO or controller value l): Pitch +-12 semitones at 100%; Wave adds to the knob position (100% = whole range); PWM +-0.45;
Spread, FM Depth, Drive, Sub Level, Width add to the knob position; Volume is a tremolo that only ducks: `gain = 1 + 0.5 (d l - |d|)`.
**LFO shapes** all start at 0 (square starts high), range -1 to 1, zero mean; 2 ms slew so saw and square edges cannot click. Evaluated per 32-sample chunk.
**Controller scale for LFO depth:** `(1 - wheelAmt) + wheelAmt * wheel + atAmt * pressure`, clamped 0 to 2; defaults leave LFOs at full depth.

**State loading:** a saved state that lacks a parameter leaves that parameter at its current value (it is not reset to default).

**SDK facts:** a switch holds at most 4 choices; longer lists use a knob with `"overlay": "menu"`. Each control occupies its own grid slot (`visibleWhen` hides it but
does not share the slot). A plugin may have up to 32 pages. The cell label is the parameter name. `formatValue()` can write any readout text and can read other
parameters. MidiEvent helpers: `isController()`, `controller()`, `controllerValue()`, `isAftertouch()` (0xD0 only; 0xA0 via `data[0]`).

## Working rules (because a session can run out of room, or the sandbox can reset)

1. One release per session. Finish, verify, package, then stop.
2. Every step ends with `ntp-16-repo.zip` and `ntp-16-<version>-mpc.zip` in outputs. Unpackaged work can be lost: it was once.
3. Tests before UI; screenshots and docs last; `./build.sh` then `./build.sh test` must pass before packaging.
4. Update this file and `CHANGELOG.md` when a release ships. Keep notes here, not only in chat.
5. To resume: unzip the repo, run `./build.sh` (fetches the pinned SDK), then read this file and start the next release.
