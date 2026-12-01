# NTP-16

**A 16-slot DCO-style oscillator-stack synthesizer for Akai MPC standalone hardware**, by Soap Box Rocket.

Stack up to 16 band-limited saw/pulse oscillators per note, fan them out as unison, octave or fifth stacks, detune and
drift them, snap their phases together with sync, add FM and shape it all with a per-note envelope. The touch screen is a
Soviet-style control-room *mimic panel* of a nuclear thermal rocket (NTP): **tank → turbopump → reactor → nozzle**.
Every column of knobs is one stage of the engine.

| FLOW page: the sound path | CONTROL page: sync, FM, envelope |
|:--:|:--:|
| ![FLOW page](docs/images/screen-flow.png) | ![CONTROL page](docs/images/screen-control.png) |

> **Note on the screenshots:** they are mock-ups rendered from the plugin's real skin files (layout, knob art, panel art,
> factory-default values), not photos of an MPC. The MPC draws text in its own font and adds a focus outline around the
> Q-Link column you touch. See [Status](#status-and-known-limitations).

## Features

- **16 oscillator slots per note**, each a saw and a pulse sharing one phase (PolyBLEP band-limited), with a saw to pulse
  blend and pulse-width control.
- **Stack layouts:** Unison, Octaves (up to 6 octaves) or Fifths (octaves plus fifths).
- **Detune:** even ladder or random fixed spread, plus slow analog-style **drift**.
- **Phase sync:** Free, reset on each Note, or **Loop** (repeated resets for flanger-like sweeps), with a skew control that
  goes from punchy (all slots aligned) to evolving (phases fanned out).
- **FM:** a per-note sine modulator at a ratio of the note frequency scales every slot's frequency.
- **Per-note ADSR**, velocity sensitivity, pitch bend (range selectable), sustain pedal.
- **Up to 8 notes** at once (oldest note stolen), stereo **Width** across the slots, **Drive** (tanh saturation).
- **7 factory programs**, 24 parameters on two touch-screen pages mapped to the Q-Link knobs.
- Runs on **32-bit and 64-bit MPCs** (MPC X, X SE, Live, Live II, One, One+, Key 61/37, Force, Live III, XL). Instrument
  only, so it does not load on the MPC Sample.

## Quick start

You need **MPC OS 3.10.1 or later**.

1. Download `ntp-16-1.0.0-mpc.zip` from the [Releases](../../releases) page (or [build it yourself](docs/BUILDING.md)) and unzip it.
2. Copy the folder **`Soap Box Rocket - VST - NTP-16`** into a folder named exactly **`VST2 Plugins`** at the top level of a
   USB drive, SD card or the MPC's internal drive. Create `VST2 Plugins` if it does not exist.
3. On the MPC open **Preferences → Enhancements (Beta)** and turn on **Enable Enhancements** and **External Plugin Support**.
4. Insert the drive (or restart the MPC). Create a plugin program on an instrument track and pick **NTP-16** under
   **External Plugins**.
5. Play it from the pads or a keyboard, then try the factory programs in the plugin's preset selector.

Full walkthrough, sound-design recipes and troubleshooting: **[User guide](docs/USER_GUIDE.md)**.

> Third-party plugins are **not supported by Akai / inMusic**, and a faulty plugin can freeze or crash the MPC.
> **Save your work often**, and test thoroughly before relying on any plugin live.

## Factory programs

| # | Program | Character |
|---|---|---|
| 1 | Init Core | Default starting point: 8 saw slots, mild spread |
| 2 | Phoebus Bass | Mono, 12 slots an octave down, punchy note-sync, a little drive |
| 3 | Rover Pad | 16 slots, octave stack, random spread, heavy drift, slow attack, wide |
| 4 | Kiwi Strings | 12 saw slots, wide spread, slow attack, free-running phases |
| 5 | NERVA Brass | 6-slot octave stack, pulse blend, drive, skewed note-sync |
| 6 | Pewee Lead | Mono 4-slot pulse lead with a touch of FM |
| 7 | Flux Flanger | Looping phase sync at 0.5 Hz for a sweeping, flanger-like motion |

## Colour palettes

Nine ready-made palettes (default: Swatch Card Night: Slate & Terracotta), including four inspired by Galina Balashova's Soviet space-station
illustrations and colorway cards. Switching is one command; see [docs/BUILDING.md](docs/BUILDING.md).

![Palette options](docs/images/palette-options.png)

## Documentation

| Document | What's in it |
|---|---|
| [docs/USER_GUIDE.md](docs/USER_GUIDE.md) | Installing, the two screens, playing, sound-design recipes, troubleshooting |
| [docs/PARAMETERS.md](docs/PARAMETERS.md) | Every parameter: range, default, where it lives, what it does |
| [docs/DESIGN.md](docs/DESIGN.md) | How the engine works, CPU measurements, test results |
| [docs/BUILDING.md](docs/BUILDING.md) | Building from source, tests, regenerating art and screenshots, network install |
| [CHANGELOG.md](CHANGELOG.md) | Version history |

## Build from source

Needs `git`, `python3` and an internet connection for the first run (the build fetches a pinned copy of Akai's
[MPC Plugin SDK](https://github.com/inmusic-software/mpc-plugin-builder-sdk) and its cross-compiler).

```bash
./build.sh          # build for 32-bit and 64-bit MPCs, run the host-simulator checks, package dist/*.zip
./build.sh test     # native DSP test harness: renders audio scenarios, reports DC, peak and CPU (needs g++)
```

Details in [docs/BUILDING.md](docs/BUILDING.md).

## Repository layout

```
src/NTP16.cpp          the whole plugin: engine, parameters, factory programs
ui.json                touch-screen layout (two pages, column Q-Link groups)
plugin.json            plugin metadata for the MPC
assets/                panel artwork (generated PNGs, committed so a build needs no Pillow)
art/make_art.py        generator for the panel artwork and colour palettes
tools/render_screens.py  renders the mock-up screenshots from the built skin
tools/patch_skin.py    post-build fix-up for light palettes (switch caption colour)
tests/dsp_test.cpp     native offline test harness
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
- **Loop sync** hard-resets phases (that is its character) and can click on bright settings.
- **FM** is a simple proportional frequency modulation, not a model of any specific hardware's linear FM.
- **Aliasing** is low but not zero: a C8 saw measured about 25 dB between harmonic and non-harmonic energy.
- Not implemented: mod wheel, aftertouch, glide / portamento, an effects section.

## Credits and legal

- Released under the [MIT License](LICENSE). Copyright © 2026 Soap Box Rocket.
- Built with Akai Professional / inMusic's [MPC Plugin SDK](https://github.com/inmusic-software/mpc-plugin-builder-sdk)
  (MIT, © inMusic Brands, Inc.), including its UI-kit knob, fader and switch artwork.
- **Inspiration:** the idea of a many-voice digitally controlled oscillator stack, as found in hardware such as
  Supercritical Synthesizers' Demon Core Oscillator. NTP-16 was written from public descriptions of that general kind of
  behaviour; it uses no firmware, schematics or other third-party code, and it is **not affiliated with or endorsed by**
  Supercritical Synthesizers.
- Not affiliated with or endorsed by Akai Professional or inMusic. "Akai", "MPC" and other product names are trademarks of
  their respective owners and are used only to describe compatibility.
- The Soviet-industrial look is an affectionate aesthetic nod to retro control-room mimic panels. "NTP" means nuclear thermal
  propulsion; there is nothing nuclear in the plugin except the styling.
