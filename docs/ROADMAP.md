# Roadmap

Written so that any working session can pick the project up from this file, without the earlier conversation.

## Where things stand: 1.3.3

What is in the repository today, built and verified (SDK simulator 19 of 19, SDK validator, envelope / wave / sub / controller / LFO tests):
16-slot oscillator stack with four wave shapes on one Wave knob, sub oscillator, per-note ADSR with per-stage curves, phase sync, FM,
mod wheel and aftertouch, four LFOs with tempo sync, four touch-screen pages (OSC, CONTROL, ENVELOPE, LFO), flat UI with a
warning strip, Soap Box Rocket logo plate, Sounds-browser tile.
50 parameters (indices 0 to 49). **Switch captions and LFO Shape pictures confirmed on an MPC (1.2.3 fix); the rest is not yet reported back from hardware.** Parameter order is permanent: new parameters are only ever appended.

Shipped: 1.0.0, 1.1.0 (mod wheel and aftertouch), 1.2.0 (LFOs), 1.2.1 (rebuilt on SDK 1.2), 1.2.2 (LFO wave icons), 1.3.3 (slot dot 16 fix), 1.3.2 (page renamed OSC, slot dots follow Voices), 1.3.1 (chord headroom and click-free voice stealing), 1.3.0 (switch captions drawn into the button pictures, nine more factory sounds, all factory sounds as categorised MPC preset files). Details in `CHANGELOG.md`.

## Next

No further release is planned yet. The first job is a test on an MPC:

- The plugin loads, all four pages draw, the Envelope widget works, the Sounds tile appears.
- CC 1 and aftertouch reach the plugin.
- Tempo modes follow the MPC tempo, and the Speed readouts change when LFO Mode is switched (the plugin asks for a display update, which rebuilds the page).
- CPU with all four LFOs on at high Voices x Notes (not measured).

Ideas noted while building 1.2, not committed to: lock the Sync mode phase to the song position while the transport runs; show units in the
screenshot mock-ups only where the MPC does (`Param::display()` returns values without units).

## Design notes worth keeping (all verified against the SDK or by test)

**Scalings** (depth d from -1 to +1, LFO or controller value l): Pitch +-12 semitones at 100%; Wave adds to the knob position (100% = whole range); PWM +-0.45;
Spread, FM Depth, Drive, Sub Level, Width add to the knob position; Volume is a tremolo that only ducks: `gain = 1 + 0.5 (d l - |d|)`.
**LFO shapes** all start at 0 (square starts high), range -1 to 1, zero mean; the saw rises. 2 ms slew so saw and square edges cannot click. Evaluated per 32-sample chunk.
**Controller scale for LFO depth:** `(1 - wheelAmt) + wheelAmt * wheel + atAmt * pressure`, clamped 0 to 2; each LFO's scaled depth is then clamped to
-1..1 (a volume depth beyond 100% would invert the signal). Defaults leave LFOs at full depth.

**LFO tests:** a pitch difference during the slew leaves the oscillators permanently out of phase, so compare restarts on Volume.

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
