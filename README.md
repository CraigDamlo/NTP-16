# NTP-16

**A 16-slot DCO-style oscillator-stack synthesizer for Akai MPC standalone hardware**, by Soap Box Rocket.

Stack up to 16 band-limited oscillators per note, each morphing through sine, triangle, saw and pulse, fan them out as unison, octave or fifth stacks, detune and
drift them, snap their phases together with sync, add FM and shape it all with a per-note envelope. The touch screen is a
clean, flat layout: four pages of four columns, and every column is one group of Q-Link controls.

| FLOW: the sound path | CONTROL: phase sync, FM, sub and controllers |
|:--:|:--:|
| ![FLOW page](docs/images/screen-flow.png) | ![CONTROL page](docs/images/screen-control.png) |

| ENVELOPE: times, sustain and a curve for each stage | LFO: one column per LFO |
|:--:|:--:|
| ![ENVELOPE page](docs/images/screen-envelope.png) | ![LFO page](docs/images/screen-lfo.png) |

> **Note on the screenshots:** they are mock-ups rendered from the plugin's real skin files (layout, knob art, panel art,
> factory-default values), not photos of an MPC. The MPC draws text in its own font and adds a focus outline around the
> Q-Link column you touch. On the ENVELOPE page the graph is a stand-in: the real one is drawn by the MPC. See [Status](#status-and-known-limitations).

## Features

- **16 oscillator slots per note** with four wave shapes on one **Wave** knob: Sine, Triangle, Saw and Pulse. The knob has
  sticky stops at each pure shape and crossfades smoothly in between, and its readout names the shape. Pulse width has its own
  control. All shapes are band-limited and level-matched.
- **Stack layouts:** Unison, Octaves (up to 6 octaves) or Fifths (octaves plus fifths).
- **Detune:** even ladder or random fixed spread, plus slow analog-style **drift**.
- **Phase sync:** Free, reset on each Note, or **Loop** (repeated resets for flanger-like sweeps), with a skew control that
  goes from punchy (all slots aligned) to evolving (phases fanned out).
- **FM:** a per-note sine modulator at a ratio of the note frequency scales every slot's frequency.
- **Per-note ADSR with a curve for each stage**: attack, decay and release times mean exactly what the graph shows, and each
  stage can be bent from slow-then-fast, through a straight line, to analog-style fast-then-slow. Drag the handles on the
  ENVELOPE page's graph, or turn the Q-Link knobs: both control the same parameters.
- **Sub oscillator:** a pure sine one or two octaves below the note. It follows the note, Coarse, Fine and pitch bend, but ignores
  Spread, Drift, FM and Width, so it stays steady and centred under the stack and keeps the low end solid.
- Velocity sensitivity, pitch bend (range selectable), sustain pedal.
- **Mod wheel and aftertouch:** each moves one of nine destinations (pitch, wave, PWM, spread, FM depth, drive, sub level, width
  or volume) by an amount from -100% to +100%. Either can also scale the depth of all four LFOs.
- **Four LFOs** with sine, triangle, saw and square shapes, free or tempo-synced, with optional restart on each note.
- **Up to 8 notes** at once (oldest note stolen), stereo **Width** across the slots, **Drive** (tanh saturation).
- **18 factory presets** in five folders (Basic, Bass, Leads, Pads, Strings and Brass), 50 parameters on four touch-screen pages mapped to the Q-Link knobs.
- **A picture tile in the Sounds browser** (Sounds → Instruments), 270 × 110 px with the Soap Box Rocket logo. Community-documented
  mechanism, **untested here**: see [tile/README.md](tile/README.md).
- Runs on **32-bit and 64-bit MPCs** (MPC X, X SE, Live, Live II, One, One+, Key 61/37, Force, Live III, XL). Instrument
  only, so it does not load on the MPC Sample.

## Quick start

You need **MPC OS 3.10.1 or later**.

1. Download `ntp-16-1.2.0-mpc.zip` from the [Releases](../../releases) page (or [build it yourself](docs/BUILDING.md)) and unzip it.
2. Copy the folder **`Soap Box Rocket - VST - NTP-16`** into a folder named exactly **`VST2 Plugins`** at the top level of a
   USB drive, SD card or the MPC's internal drive. Create `VST2 Plugins` if it does not exist.
3. On the MPC open **Preferences → Enhancements (Beta)** and turn on **Enable Enhancements** and **External Plugin Support**.
4. Insert the drive (or restart the MPC). Create a plugin program on an instrument track and pick **NTP-16** under
   **External Plugins**.
5. Play it from the pads or a keyboard, then try the factory presets in the plugin's preset browser.

Full walkthrough, sound-design recipes and troubleshooting: **[User guide](docs/USER_GUIDE.md)**.

> Third-party plugins are **not supported by Akai / inMusic**, and a faulty plugin can freeze or crash the MPC.
> **Save your work often**, and test thoroughly before relying on any plugin live.

## Factory presets

| # | Program | Character |
|---|---|---|
| 1 | Init Core | Default starting point: 8 saw slots, mild spread |
| 2 | Phoebus Bass | Mono 12-slot bass with a -1 octave sub, punchy note-sync, a little drive |
| 3 | Rover Pad | 16 slots, octave stack, random spread, heavy drift, slow attack, wide |
| 4 | Kiwi Strings | 12 saw slots, wide spread, slow attack, free-running phases |
| 5 | NERVA Brass | 6-slot octave stack, pulse blend, drive, skewed note-sync |
| 6 | Pewee Lead | Mono 4-slot pulse lead with a touch of FM |
| 7 | Glass Choir | 16 pure-sine slots in an octave stack: an organ-like choir of tones, slow attack |
| 8 | Hollow Bass | Mono triangle bass with a sub underneath: soft, hollow and round |
| 9 | Flux Flanger | Looping phase sync at 0.5 Hz for a sweeping, flanger-like motion |
| 10 | Idle Core | Playable default: 6 notes, wide, mod wheel fades in vibrato, aftertouch widens the spread |
| 11 | XE Prime | Mono 8-slot saw lead with a sub, drive and wheel vibrato |
| 12 | Jackass Flats | Mono 4-slot pulse lead, hollow and swimming (LFO on pulse width) |
| 13 | Dumbo | Four-note FM pluck, aftertouch adds FM |
| 14 | Tory II | Mono power-fifth lead with heavy drive, aftertouch adds more |
| 15 | Timberwind | 12-slot warm swell, slow wave drift, mod wheel opens it up |
| 16 | Pluto Drift | 16-slot four-octave stack with a sub, random spread, slowly moving spread and width |
| 17 | Orion Drive | Pulse pad with a tempo-synced tremolo (1/8) for a pulsing feel; set LFO Mode to Tempo |
| 18 | Nuclear Furnace | Breathing, slightly metallic FM pad, aftertouch adds FM |

## Colour palettes

Ten ready-made palettes. The default, **Logo Red**, takes its red, cyan and yellow from the Soap Box Rocket logo on a slate base.
Others include slate-and-terracotta, olive, green-and-amber, steel-blue, and four inspired by the colours in Galina Balashova's
space-station interior illustrations and colorway cards. Switching is one command (`python3 art/make_art.py --palette NAME --write-ui`);
see [docs/BUILDING.md](docs/BUILDING.md).

## Documentation

| Document | What's in it |
|---|---|
| [docs/USER_GUIDE.md](docs/USER_GUIDE.md) | Installing, the four screens, playing, sound-design recipes, troubleshooting |
| [docs/PARAMETERS.md](docs/PARAMETERS.md) | Every parameter: range, default, where it lives, what it does |
| [docs/DESIGN.md](docs/DESIGN.md) | How the engine works, CPU measurements, test results |
| [docs/BUILDING.md](docs/BUILDING.md) | Building from source, tests, regenerating art and screenshots, network install |
| [docs/ROADMAP.md](docs/ROADMAP.md) | What is planned next, design notes, how to resume |
| [CHANGELOG.md](CHANGELOG.md) | Version history |
| [NOTICE.md](NOTICE.md), [brand/README.md](brand/README.md) | Licenses, the logo carve-out, third-party notices |

## Build from source

Needs `git`, `python3` and an internet connection for the first run (the build fetches a pinned copy of Akai's
[MPC Plugin SDK](https://github.com/inmusic-software/mpc-plugin-builder-sdk) and its cross-compiler).

```bash
./build.sh          # build for 32-bit and 64-bit MPCs, run the host-simulator checks, package dist/*.zip
./build.sh test     # envelope, wave, sub, controller and LFO checks + native audio harness: DC, peak and CPU (needs g++)
```

Details in [docs/BUILDING.md](docs/BUILDING.md).

## Repository layout

```
src/NTP16.cpp          the plugin: engine and parameters (factory sounds are in presets/presets.json)
src/shaped_env.h       the ADSR envelope with per-stage curves
src/modulation.h       modulation destinations and scalings
src/lfo.h              LFO shapes, modes and tempo maths
ui.json                touch-screen layout (four pages, column Q-Link groups)
plugin.json            plugin metadata for the MPC
assets/                panel artwork (generated PNGs, committed so a build needs no Pillow)
art/make_art.py        generator for the panel artwork and colour palettes
brand/                 Soap Box Rocket logo files (NOT MIT: see brand/README.md)
tools/render_screens.py  renders the mock-up screenshots from the built skin
tools/patch_skin.py    post-build fix-up for light palettes (switch caption colour)
tools/add_envelope.py  post-build step that adds the MPC's Envelope widget to the ENVELOPE page
tile/                  the Sounds-browser tile (soundsmode.png); drop a 0000-Default.xpl here to make it tappable
tests/env_test.cpp     numerical checks for the envelope (stage timing, curves, retrigger)
tests/mod_test.cpp     mod wheel and aftertouch checks through the engine
tests/lfo_test.cpp     LFO shapes, tempo maths, restart and tempo through the engine
tests/dsp_test.cpp     native offline audio test harness
build.sh               build / test / package helper
docs/                  documentation and screenshots
```

## Status and known limitations

- **Not yet tested on MPC hardware.** It builds for both ARM targets and passes the SDK's host-simulator checks (load,
  render, state round-trip, parameter sweep, stability) on a desktop, but nobody has run it on a device yet. Please report
  what you find.
- **CPU:** total oscillators = Voices × Notes. The worst case (16 × 8 = 128) measured about 106 µs per 2.9 ms block on a
  desktop CPU; MPC ARM cores are considerably slower, so on 32-bit models keep Voices × Notes modest (roughly 32 to 48 as a
  starting point) and watch the MPC's CPU meter. See [docs/DESIGN.md](docs/DESIGN.md).
- **The ENVELOPE page's graph is untested.** It uses the MPC's built-in Envelope widget, which the SDK calls "advanced; test on
  hardware", and it is added to the skin by a post-build script. Everything is validated by the SDK's checks, but only an MPC can
  show whether the graph draws, the handles drag, and the curve direction matches what you hear. If it misbehaves, build without
  the widget: `NO_ENVELOPE_WIDGET=1 ./build.sh` keeps the ENVELOPE page's knobs and leaves the graph area blank.
- **Loop sync** hard-resets phases (that is its character) and can click on bright settings.
- **FM** is a simple proportional frequency modulation, not a model of any specific hardware's linear FM.
- **Aliasing** is lowest for the smoother shapes. At C8, the worst case, non-harmonic energy measured about 25 dB below the
  harmonics for saw, 50 dB for triangle and 80 dB for sine.
- **The Wave readout width is unverified on the MPC.** Between stops it reads like "Saw>Pls 40"; it fits the label in my
  measurements, but the MPC's font may differ.
- **Mod wheel and aftertouch are untested on hardware:** the tests send the MIDI messages directly to the plugin.
- Not implemented: glide / portamento, an effects section.

## Credits and legal

- **Code and docs:** [MIT License](LICENSE), © 2026 Soap Box Rocket.
- **Name and logo:** "Soap Box Rocket" and the rocket logo are trademarks of, and the logo artwork is © 2026, Soap Box Rocket, **all rights
  reserved**. They are *not* covered by the MIT license; see [brand/README.md](brand/README.md). If you fork this project, replace them.
- **Built with** Akai Professional / inMusic's [MPC Plugin SDK](https://github.com/inmusic-software/mpc-plugin-builder-sdk)
  (MIT, © inMusic Brands, Inc.), including its UI-kit knob, fader and switch artwork.
- **Not affiliated** with Akai Professional, inMusic or Supercritical Synthesizers. NTP-16 was inspired by the general idea of a
  many-voice DCO oscillator stack; it uses no firmware, schematics or other third-party code.
- Full list of licenses and notices: [NOTICE.md](NOTICE.md).
- "NTP" in the name is a nod to nuclear thermal propulsion; there is nothing nuclear in the plugin.
