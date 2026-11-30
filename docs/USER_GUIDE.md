# NTP-16 user guide

NTP-16 is an instrument plugin for Akai MPC standalone hardware. This guide covers installing it, finding your way around
the two screens, playing it, and getting good sounds out of it.

![FLOW page](images/screen-flow.png)

*(Mock-up rendered from the plugin's skin files, not a photo of an MPC.)*

## 1. Before you start

- **MPC OS 3.10.1 or later.** Older versions ignore external plugins entirely. Check **Preferences → Info**.
- **Supported models:** MPC X, X SE, Live, Live II, One, One+, Key 61, Key 37, Force, Live III, XL and later.
  NTP-16 is an *instrument*, so it does **not** load on the MPC Sample (which accepts effects only).
- **Third-party plugins are not supported by Akai / inMusic**, and a faulty plugin can make the MPC freeze or crash. Save
  your work often and test before using it live.

## 2. Installing

1. Get `ntp-16-1.0.0-mpc.zip` (from the repository's Releases page, or build it: see [BUILDING.md](BUILDING.md)) and unzip it.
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

**Updating:** copy the new folder over the old one, then remove and re-add the plugin on the track (restart the MPC if the
screens changed). **Uninstalling:** delete the folder from `VST2 Plugins`. Projects that used it still open, but the sound
will be missing.

## 3. Playing it

Play from the pads, a keyboard or the sequencer.

- **Velocity** scales the level (soft notes are quieter, but never silent).
- **Pitch bend** works with the range set by **Bend** (default 2 semitones).
- **Sustain pedal** (MIDI CC 64) holds notes. **All Notes Off** is supported.
- **Notes** sets the maximum number of simultaneous notes (1 to 8). When you play more, the oldest note is stolen. Set
  **Notes = 1** for a monophonic instrument.
- The factory programs are in the plugin's **preset selector** on the MPC. Choosing one snaps all parameters to its values.

## 4. The two screens

The panel is a control-room *mimic diagram* of a nuclear thermal rocket. Hydrogen flows left to right through four
stages, and **each column is one stage**. When you touch a control, the MPC outlines its whole column; the four Q-Link knobs
of that column then control its four parameters.

### FLOW page: the sound path

| Column | Stage | Parameters | What it does to the sound |
|---|---|---|---|
| 1 | **БАК** (tank) | Coarse, Fine, Wave, PWM | The raw material: pitch, and the saw-to-pulse blend and pulse width |
| 2 | **ТУРБОНАСОС** (turbopump) | Voices, Layout, Octaves, Notes | How the oscillators are stacked: how many slots, in what intervals, and how many notes |
| 3 | **РЕАКТОР** (reactor) | Spread, Spread Mode, Drift | Detune and instability across the slots. The 16 glowing **ТВЭЛ** (fuel elements) are the 16 slots |
| 4 | **СОПЛО** (nozzle) | Volume, Drive, Width, Bend | Output: level, saturation, stereo spread, pitch-bend range |

### CONTROL page: sync, FM and envelope

![CONTROL page](images/screen-control.png)

| Column | Stage | Parameters | What it does |
|---|---|---|---|
| 1 | **БАРАБАНЫ** (control drums) | Sync Mode, Sync Rate, Sync Skew | Phase sync: when and how the slots' phases are reset |
| 2 | **КОНТУР** (loop) | FM Depth, FM Ratio | Frequency modulation. The pressure gauge and temperature bar are decoration |
| 3 | **ПУСК** (start) | Attack, Decay, Sustain, Release | The per-note envelope |
| 4 | **ЯРД-16** | none | Nameplate |

### Operating the controls

- **Touch** a control to select its column. **Turn the Q-Link knob** under it, or the **data wheel**, to change it.
- **Double-tap** a control to open a large edit overlay.
- Models with fewer than 16 Q-Link knobs reach the same four-parameter groups four at a time.
- Full parameter ranges and defaults are in [PARAMETERS.md](PARAMETERS.md).

## 5. Sound-design recipes

Starting points, not rules. Start from **Init Core** and change only what is listed.

**Fat unison bass.** Voices 12, Notes 1, Coarse −12, Spread 30 to 40, Wave 20, Sync Mode Note with Skew 0, Drive 30,
short Decay with Sustain around 60. (This is close to the *Phoebus Bass* program.) Skew 0 puts every slot at the same
phase on each note-on, which gives a punchy attack before the detune pulls them apart.

**Wide, slowly moving pad.** Voices 16, Spread 60 with Spread Mode Random, Drift 40, Sync Mode Free, Width 85, Attack and
Release near a second or more. (See *Rover Pad*, *Kiwi Strings*.)

**Octave drone.** Layout Octaves, Octaves 4 to 6, Voices 12 to 16, low Spread, some Drift, long Release. Each slot is
assigned an octave in turn, so the stack covers the range you choose.

**Root-and-fifth power stack.** Layout Fifths with Octaves 2 or 3. Slots alternate between roots and fifths spread across
octaves. Keep Voices modest and Spread low for a cleaner interval.

**Flanger-like sweep.** Sync Mode Loop, Sync Rate 0.2 to 2 Hz, Sync Skew 0, a little Spread (5 to 20). The slightly
detuned slots drift out of phase between resets and snap back together at each reset, which sweeps the spectrum. (See *Flux
Flanger*.) Very bright settings with fast rates can click; see the tips below.

**Pulse lead with a bite of FM.** Voices 4, Notes 1, Wave 70, PWM 40, FM Depth 20 with FM Ratio 2, a little Drive. (See
*Pewee Lead*.)

## 6. Tips

- **Wave** is a blend: 0% is all saw, 100% is all pulse. **PWM** only matters when Wave is above 0.
- **Spread Mode Even** spreads detune in a symmetric ladder; **Random** uses a fixed random pattern per slot.
- **Sync Mode Free** gives every note random starting phases (organic). **Note** resets phases on each note-on (consistent,
  punchy). **Loop** resets repeatedly at **Sync Rate**.
- **Sync Skew** is how far apart the phases are fanned out when they are reset: 0% all aligned, 100% spread evenly.
- **Width** at 0% is mono. At 100% the slots are spread far left and right.
- **Drive** adds saturation and is level-compensated, but the character changes a lot, so re-check **Volume**.
- **CPU:** total oscillators = **Voices × Notes**. If the MPC crackles or its CPU meter climbs, lower **Voices** or **Notes**.
  Details in [DESIGN.md](DESIGN.md).

## 7. Troubleshooting

| Problem | Try |
|---|---|
| NTP-16 is not in the plugin list | MPC OS must be 3.10.1 or later. Both **Enable Enhancements** and **External Plugin Support** must be on. The folder must be inside a top-level `VST2 Plugins` folder with its name unchanged. Restart the MPC. Make sure you are looking in a **plugin program** (instrument), not an effect slot |
| It does not appear on an MPC Sample | The MPC Sample loads effects only. NTP-16 is an instrument |
| No sound | Check the track plays the plugin program, **Volume** is not at its minimum, and **Notes** is at least 1 |
| Crackling or high CPU | Reduce **Voices** and/or **Notes**; avoid FM plus Loop sync at maximum Voices on older 32-bit models |
| Clicks with Loop sync | Lower **Sync Rate**, increase **Spread** slightly, use **Note** mode, or lower **Drive** |
| The MPC freezes or crashes | Remove the folder from `VST2 Plugins` and restart. Please report what you were doing; see below |
| A control looks different from the screenshots | The screenshots are mock-ups. The MPC uses its own font and draws a focus outline |

## 8. Reporting problems

NTP-16 has not yet been tested on real MPC hardware, so reports are valuable. Please include your MPC model, its OS version,
the NTP-16 version (1.0.0), the program and parameter values in use, and what happened (crackle, freeze, wrong look).
