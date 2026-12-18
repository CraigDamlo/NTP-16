# NTP-16 user guide

NTP-16 is an instrument plugin for Akai MPC standalone hardware. This guide covers installing it, finding your way around
the four screens, playing it, and getting good sounds out of it.



## 1. Before you start

- **MPC OS 3.10.1 or later.** Older versions ignore external plugins entirely. Check **Preferences → Info**.
- **Supported models:** MPC X, X SE, Live, Live II, One, One+, Key 61, Key 37, Force, Live III, XL and later.
  NTP-16 is an *instrument*, so it does **not** load on the MPC Sample (which accepts effects only).
- **Third-party plugins are not supported by Akai / inMusic**, and a faulty plugin can make the MPC freeze or crash. Save
  your work often and test before using it live.

## 2. Installing

1. Get `ntp-16-1.2.0-mpc.zip` (from the repository's Releases page, or build it: see [BUILDING.md](BUILDING.md)) and unzip it.
2. Copy the folder **`Soap Box Rocket - VST - NTP-16`** into a folder named exactly **`VST2 Plugins`** at the top level of a
   USB drive, SD card or the MPC's internal drive. Create `VST2 Plugins` if needed. You should end up with:

   ```
   <drive>/VST2 Plugins/Soap Box Rocket - VST - NTP-16/plugin.json
   <drive>/VST2 Plugins/Soap Box Rocket - VST - NTP-16/version.xml
   <drive>/VST2 Plugins/Soap Box Rocket - VST - NTP-16/VST/...
   <drive>/VST2 Plugins/Soap Box Rocket - VST - NTP-16/Plugin Skins/...
   ```

   Keep the folder name exactly as it is. The MPC uses it to find the plugin.
3. On the MPC open **Preferences → Enhancements (Beta)** and turn on both **Enable Enhancements** and **External Plugin
   Support**. The plugin stays hidden until both are on.
4. Insert the drive (or restart the MPC if the plugin does not appear).
5. On an instrument track, create a **plugin program** and choose **NTP-16** from the **External Plugins** list.

**Finding it in the Sounds browser.** After installing and restarting, NTP-16 should appear as a picture tile (the Soap Box Rocket
logo and "NTP-16") under **Sounds → Instruments**. This relies on a mechanism the MPC community discovered rather than anything in Akai's
SDK, and it is untested with NTP-16. If the tile appears but tapping it does nothing, the plugin needs a **Default preset**: see
[tile/README.md](../tile/README.md). If there is no tile, you can still add NTP-16 from the plugin list as in step 5.

**Updating:** copy the new folder over the old one, then remove and re-add the plugin on the track (restart the MPC if the
screens changed). **Uninstalling:** delete the folder from `VST2 Plugins`. Projects that used it still open, but the sound
will be missing.

## 3. Playing it

Play from the pads, a keyboard or the sequencer.

- **Velocity** scales the level (soft notes are quieter, but never silent).
- **Pitch bend** works with the range set by **Bend** (default 2 semitones).
- **Mod wheel** and **aftertouch** move whatever you choose in the CONTROLLERS column (see below).
- **Sustain pedal** (MIDI CC 64) holds notes. **All Notes Off** is supported.
- **Notes** sets the maximum number of simultaneous notes (1 to 8). When you play more, the oldest releasing note is stolen
  first (it fades out over 4 ms). Each note is scaled by 1/√Notes so chords keep their headroom: a high Notes setting makes single
  notes quieter, and **Volume** brings them back. Set **Notes = 1** for a monophonic instrument.
- The factory presets are in the MPC's **preset browser** for the plugin, grouped in folders (Basic, Bass, Leads, Pads, Strings and Brass). Choosing one snaps all parameters to its values. The first one, **Idle Core**, is the sound a new instance starts with.

## 4. The four screens

Each page is a grid of four columns, and **each column is a group of four Q-Link controls**. When you touch a control, the MPC outlines its whole
column; the four Q-Link knobs of that column then control its parameters. The column titles tell you what each group does.

### OSC page: the sound path

![OSC page](images/screen-flow.png)

| Column | Stage | Parameters | What it does to the sound |
|---|---|---|---|
| 1 | **OSCILLATOR** | Coarse, Fine, Wave, PWM | The raw material: pitch, the wave shape (Sine, Triangle, Saw, Pulse) and the pulse width |
| 2 | **STACK** | Voices, Layout, Octaves, Notes | How the oscillators are stacked: how many slots, in what intervals, and how many notes |
| 3 | **DETUNE** | Spread, Spread Mode, Drift | Detune and instability across the slots. The 16 dots are the oscillator slots: as many light up as Voices is set to |
| 4 | **OUTPUT** | Volume, Drive, Width, Bend | Output: level, saturation, stereo spread, pitch-bend range |

### CONTROL page: phase sync, FM, sub and controllers

![CONTROL page](images/screen-control.png)

| Column | Stage | Parameters | What it does |
|---|---|---|---|
| 1 | **PHASE SYNC** | Sync Mode, Sync Rate, Sync Skew | Phase sync: when and how the slots' phases are reset |
| 2 | **AUXILIARY** | FM Depth, FM Ratio, Sub Level, Sub Octave | Frequency modulation, and the sub oscillator |
| 3 | **CONTROLLERS** | Wheel Dest, Wheel Amount, Touch Dest, Touch Amount | What the mod wheel and aftertouch move, and how far |
| 4 | Logo plate | none | The Soap Box Rocket logo and model name |

**Using the controllers.** Pick a **Dest** (double-tap for the list) and set its **Amount**. The controller's position times the
Amount is added to the knob's setting; a negative Amount moves it the other way. At 100%, Pitch moves 12 semitones, PWM moves 45
points, and the others can cover their whole knob. The knob on screen does not move. Both controllers may share a destination:
their effects add.

**Volume** is different: it only ever turns the sound down. At +100% the level is half with the wheel down and full with it up;
at -100% it is half with the wheel down and silent with it up.

With polyphonic aftertouch, the hardest-pressed key sets the value for all notes.

### ENVELOPE page: times, sustain and curves

![ENVELOPE page](images/screen-envelope.png)

| Column | Parameters | What it does |
|---|---|---|
| 1 | Attack, Decay, Sustain, Release | The per-note envelope |
| 2 | Atk Curve, Dec Curve, Rel Curve | The shape of each stage |
| 3 and 4 | (graph) | The envelope drawn live. Drag its handles, or turn the knobs: they control the same parameters |

**What the times mean.** They are real durations, exactly as drawn on the graph's time axis:

- **Attack:** time to rise from the current level to full level.
- **Decay:** time to fall from full level to the Sustain level.
- **Sustain:** the level held while the key is down (a level, not a time).
- **Release:** time to fall from the level at note-off to silence.

**What the curves do.** Each stage has its own curve, from -100% to +100%:

- **0%** is a straight line.
- **Positive** values are *fast then slow*, like an analog envelope. +100% is strongly exponential. Positive curves on
  decay and release give a natural, ringing tail; a positive attack curve gives a snappy, plucky start.
- **Negative** values are the mirror image: *slow then fast*. A negative attack curve gives a swelling, slightly delayed
  onset; a negative release curve gives a tail that holds, then drops away.

Every stage ends exactly on time, whatever its curve, so the timings on the graph stay true.

**Using the graph.** Drag a round handle to change its stage's time or the sustain level, and drag the small diamond on a
segment to bend that stage's curve. The knobs and the graph always agree, because they are the same parameters. The graph is
drawn by the MPC itself, so its details (handle shapes, how it spaces the stages) may differ slightly from the screenshot,
which is a mock-up. See [Troubleshooting](#7-troubleshooting) if the graph misbehaves.

### LFO page: four modulators

![LFO page](images/screen-lfo.png)

One column per LFO. **Dest** picks what it moves (the same nine destinations as the controllers, or Off), **Shape** is Sine, Tri,
Saw (rising) or Sqr, **Speed** sets the rate and **Depth** how far, in either direction. On Pitch, 100% is ±12 semitones, so 1% to
2% is a gentle vibrato. On Volume the LFO only ducks. Two LFOs on one destination add up.

**LFO Mode**, at the bottom of the PHASE SYNC column on the CONTROL page, applies to all four:

| Mode | Speed means | A new note |
|---|---|---|
| Free | Hz | does not affect the LFOs |
| Note | Hz | restarts them |
| Sync | note length at the MPC tempo | does not affect the LFOs |
| S+N | note length at the MPC tempo | restarts them |

The LFOs are shared by all notes, so in the Note modes a new note also restarts them for notes still sounding. In the tempo modes
the rate follows the tempo but the cycle is not aligned to the bar. Bar lengths assume 4/4.

To fade the LFOs in with the wheel, set **Wheel Dest** to **LFO Depth** and **Wheel Amount** to 100%: they are then silent with the
wheel down and at their set depth with it up.

### Operating the controls

- **Touch** a control to select its column. **Turn the Q-Link knob** under it, or the **data wheel**, to change it.
- **Double-tap** a control to open a large edit overlay.
- Models with fewer than 16 Q-Link knobs reach the same groups four at a time.
- Full parameter ranges and defaults are in [PARAMETERS.md](PARAMETERS.md).

## 5. Sound-design recipes

Starting points, not rules. Start from **Init Core** and change only what is listed.

**Fat unison bass.** Voices 12, Notes 1, Sub Level 45 with Sub Octave -1, Spread 30 to 40, Wave 73 (a touch of pulse over saw), Sync Mode Note with Skew 0, Drive 30. On
the ENVELOPE page: short Decay (300 ms) with Sustain around 60%, Release 80 ms, Dec Curve and Rel Curve +80%. (This is close
to the *Phoebus Bass* program.) Skew 0 puts every slot at the same phase on each note-on, which gives a punchy attack before
the detune pulls them apart.

**Solid low end.** Add **Sub Level** (try 30 to 60%) to any stack patch. A bank of detuned saws spreads its fundamental across
slightly different pitches, which smears the bass. The sub is a single steady sine an octave below, so the weight stays put. Use
**-2 Oct** for a rumble two octaves down, on speakers that reach it.

**Wide, slowly moving pad.** Voices 16, Spread 60 with Spread Mode Random, Drift 40, Sync Mode Free, Width 85. Envelope: Attack
around a second, Release a second or more, curves modest (20 to 50%). (See *Rover Pad*, *Kiwi Strings*.)

**Plucked or percussive.** Short Attack, medium Decay, Sustain near 0, and Atk Curve and Dec Curve at +80 to +100%. The
stage ends are exact, so Decay is the time the pluck actually takes to fade to the sustain level.

**Swell.** Attack 1 to 2 seconds with Atk Curve at -60% (slow start, quick finish), or at 0% for a steady ramp.

**Glass choir.** Wave at the Sine stop (0%), Voices 16, Layout Octaves with Octaves 3, Spread 25, Drift 30, Sync Free, slow
Attack and long Release. A stack of pure sines is very smooth. (See *Glass Choir*.) Try a little FM Depth for bell tones.

**Hollow bass.** Wave at the Triangle stop (33%), Voices 6, Notes 1, Sub Level 55, light Spread, a little Drive. (See *Hollow Bass*.)

**Octave drone.** Layout Octaves, Octaves 4 to 6, Voices 12 to 16, low Spread, some Drift, long Release. Each slot is
assigned an octave in turn, so the stack covers the range you choose.

**Root-and-fifth power stack.** Layout Fifths with Octaves 2 or 3. Slots alternate between roots and fifths spread across
octaves. Keep Voices modest and Spread low for a cleaner interval.

**Flanger-like sweep.** Sync Mode Loop, Sync Rate 0.2 to 2 Hz, Sync Skew 0, a little Spread (5 to 20). The slightly
detuned slots drift out of phase between resets and snap back together at each reset, which sweeps the spectrum. (See *Flux
Flanger*.) Very bright settings with fast rates can click; see the tips below.

**Pulse lead with a bite of FM.** Voices 4, Notes 1, Wave 90 (mostly pulse), PWM 40, FM Depth 20 with FM Ratio 2, a little Drive. (See
*Pewee Lead*.)

## 6. Tips

- **Wave** sweeps Sine, Triangle, Saw, Pulse, with a sticky stop at each pure shape (the four glyphs beside the knob's name are
  the stops). Between stops two neighbouring shapes crossfade, and the readout says so, for example "Tri>Saw 40" (40% of the way
  from triangle to saw). **PWM** only matters in the pulse zone, above the Saw stop. All shapes are level-matched, so sweeping
  Wave changes the tone, not the loudness.
- **Sine** is the purest: a stack of detuned sines sounds like a choir or organ, and it is the cleanest carrier for **FM**.
  **Triangle** is soft and hollow, good for pads and round basses. **Saw** is the bright classic. **Pulse** is hollow and nasal.
- **Spread Mode Even** spreads detune in a symmetric ladder; **Random** uses a fixed random pattern per slot.
- **Sync Mode Free** gives every note random starting phases (organic). **Note** resets phases on each note-on (consistent,
  punchy). **Loop** resets repeatedly at **Sync Rate**.
- **Sync Skew** is how far apart the phases are fanned out when they are reset: 0% all aligned, 100% spread evenly.
- **Width** at 0% is mono. At 100% the slots are spread far left and right.
- **Envelope curves** are per stage: a straight line (0%) sounds clean and clinical, positive curves sound more analog.
- **Sub** follows the note, Coarse, Fine and pitch bend, and ignores Spread, Drift, FM and Width. Playing a patch low and using the
  sub is better than dropping Coarse, because the sub follows Coarse and can fall below what small speakers reproduce. A -1 octave
  sub under a note at 82 Hz is at 41 Hz: use headphones or full-range speakers to judge it.
- **Drive** adds saturation and is level-compensated, but the character changes a lot, so re-check **Volume**.
- **CPU:** total oscillators = **Voices × Notes**. If the MPC crackles or its CPU meter climbs, lower **Voices** or **Notes**.
  Details in [DESIGN.md](DESIGN.md).

## 7. Troubleshooting

| Problem | Try |
|---|---|
| NTP-16 is not in the plugin list | MPC OS must be 3.10.1 or later. Both **Enable Enhancements** and **External Plugin Support** must be on. The folder must be inside a top-level `VST2 Plugins` folder with its name unchanged. Restart the MPC. Make sure you are looking in a **plugin program** (instrument), not an effect slot |
| No picture tile under Sounds → Instruments, or tapping it does nothing | The tile is an unofficial, untested feature. Restart the MPC (it indexes at start-up). A tile with no Default preset does nothing when tapped: see [tile/README.md](../tile/README.md). You can always add NTP-16 from the plugin list instead |
| It does not appear on an MPC Sample | The MPC Sample loads effects only. NTP-16 is an instrument |
| Wheel or aftertouch does nothing | Set both **Dest** and a non-zero **Amount**, and check the controller sends CC 1 or pressure. This is untested on hardware, so please report it |
| No sound | Check the track plays the plugin program, **Volume** is not at its minimum, and **Notes** is at least 1 |
| Crackling or high CPU | Reduce **Voices** and/or **Notes**; avoid FM plus Loop sync at maximum Voices on older 32-bit models |
| Clicks with Loop sync | Lower **Sync Rate**, increase **Spread** slightly, use **Note** mode, or lower **Drive** |
| The MPC freezes or crashes | Remove the folder from `VST2 Plugins` and restart. Please report what you were doing; see below |
| The ENVELOPE page's graph is blank, will not drag, or the page does not load | The graph is the MPC's built-in Envelope widget, which is untested on hardware. The knobs on the page edit the same parameters. If it misbehaves, build without the widget (`NO_ENVELOPE_WIDGET=1 ./build.sh`, see [BUILDING.md](BUILDING.md)) and please report what happened |
| The drawn curve bends the opposite way to what you hear | Report it. The curve direction is a single sign in `src/shaped_env.h` and is easy to flip |
| A control looks different from the screenshots | The screenshots are mock-ups. The MPC uses its own font and draws a focus outline |

## 8. Reporting problems

NTP-16 has not yet been tested on real MPC hardware, so reports are valuable. Please include your MPC model, its OS version,
the NTP-16 version (1.2.0), the program and parameter values in use, and what happened (crackle, freeze, wrong look).
