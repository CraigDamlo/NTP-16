# Building and developing

## Requirements

- `git` and `python3` (3.8 or newer)
- Internet access on the first build: it fetches a pinned copy of Akai's
  [MPC Plugin SDK](https://github.com/inmusic-software/mpc-plugin-builder-sdk) into `.sdk/`, and the SDK's build tool sets up its
  cross-compiler. If that step fails, see the SDK's own `docs/building.md`.
- For `./build.sh test`: a C++17 compiler (`g++`)
- For `./build.sh art` and `./build.sh screens`: [Pillow](https://python-pillow.org/) and [numpy](https://numpy.org/) (`pip install pillow numpy`)
  and the DejaVu and Liberation fonts (on Debian/Ubuntu: `fonts-dejavu-core fonts-liberation`)

## Build, test, package

```bash
./build.sh
```

This stages the project into the SDK, builds for 32-bit ARM (`ntp-16-arm32.so`) and 64-bit ARM (`ntp-16-arm64.so`) plus a
native test build, runs the SDK host simulator, and packages everything. Outputs:

```
build/Soap Box Rocket - VST - NTP-16/    the folder to copy to the MPC
build/host-sim-test.wav                  3 seconds rendered by the host simulator
dist/ntp-16-1.3.0-mpc.zip                the release zip (includes INSTALL.txt)
```

The simulator ends with `Result: PASS (19 passed, 0 warnings, 0 failures)`. Fix every failure before putting anything on an
MPC, which has no crash protection for plugins.

### SDK version

`build.sh` pins the SDK commit it was developed against (`SDK_REF`). To try a newer SDK, change `SDK_REF` and re-run;
re-run the tests before trusting the result.

### The Sounds-browser tile

`tile/soundsmode.png` (270 × 110, drawn by `art/make_tile.py`; regenerate with `./build.sh tile`) is copied into the built plugin at
`Plugin Skins/browser_images/soundsmode.png`, and any `tile/*.xpl` into `Presets/`. This mechanism comes from the community
(see [tile/README.md](../tile/README.md)), not from Akai's SDK, and is untested with NTP-16: if it misbehaves, build without it with
`NO_SOUNDS_TILE=1 ./build.sh`.

### Post-build steps

After the SDK builds the plugin, `build.sh` runs three small steps on the generated touch-screen skin, then the SDK's validator:

1. `tools/patch_skin.py`: for *light* palettes only, makes the switch captions light (see below).
2. `tools/add_envelope.py`: adds the MPC's native **Envelope widget** to the ENVELOPE page, bound to Attack, Decay, Sustain,
   Release and the three curve parameters. The SDK's `ui.json` cannot express this widget. It reads its colours from
   `art/envelope_style.json`, which `make_art.py --write-ui` writes. **This widget is untested on hardware**; if it misbehaves,
   build without it: `NO_ENVELOPE_WIDGET=1 ./build.sh`.
3. `validate.py` (the SDK's checker) on the finished plugin folder.

## Tests

```bash
./build.sh test
```

Runs four things. **`tests/env_test.cpp`** checks the envelope numerically (stage lengths, curves, retrigger, no clicks).
**`tests/wave_test.cpp`** checks the wave shapes (the Wave knob's stops and crossfade, labels, level matching, DC, sine accuracy,
phase alignment, and alias energy measured with an FFT). **`tests/sub_test.cpp`** drives the real plugin and checks the
sub's pitch (-1 and -2 octaves), its level, that it follows Coarse, ignores Spread and Drift, and is centred. The audio harness is
**`tests/dsp_test.cpp`**
**`tests/dsp_test.cpp`** (which includes `src/NTP16.cpp` directly) renders six scenarios and prints peak, DC and CPU per block;
WAV files land in `build/test-audio/` so you can listen to them.

## DSP test harness (details)

```bash
./build.sh test
```

Compiles `tests/dsp_test.cpp` (which includes `src/NTP16.cpp` directly), renders six scenarios and prints peak, DC and CPU per
block. WAV files land in `build/test-audio/` so you can listen to them.

## Changing the plugin

- **Engine and parameters:** `src/NTP16.cpp`. **Append new parameters at the end** (the order is saved in projects) and add
  them to `presets/presets.json` by parameter id (a preset leaves out any value that stays at its default).
- **Layout:** `ui.json`. Each page is a 4 × 4 grid in reading order (row by row), grouped into Q-Link **columns**. The ENVELOPE
  page's graph is not in `ui.json` (see post-build steps); its area, columns 3 and 4, is left empty there. Use the
  parameter's display name, as in the code. See the SDK's `docs/ui-guide.md`.
- **Logo:** `make_art.py` draws the logo from `brand/soap-box-rocket-logo-name.png` onto the CONTROL page's logo plate. The logo is
  not MIT licensed (see `brand/README.md`); forks should replace it. If the file is missing, a text placeholder is drawn.
- **Artwork and colours:** `art/make_art.py` draws the flat background art for the four pages: column titles with coloured tabs, thin column rules, the
  warning strip along the bottom, and the logo plate. Nothing is drawn over a control. The generated PNGs in `assets/` are committed, so ordinary builds do not need Pillow.
  - Switch colour palette (art **and** the knob accent colour in `ui.json`) with one command, then rebuild:
    `python3 art/make_art.py --palette cosmodrome --write-ui && ./build.sh && ./build.sh screens`
  - Palettes: `logo-red` (default), `swatch-night`, `olive`, `mimic`, `cosmodrome`, `uranium`, `hazard`, `balashova-night`, `balashova-paper`, `swatch-paper`. Add your own
    in the `PALETTES` table. See the comparison in `docs/images/palette-options.png`.
  - `swatch-*` are drawn from the colours on a 1976 artificial-leather colorway card signed by Balashova, and add
    swatch-coloured stage tabs (jade, powder blue, pale yellow, terracotta) on each column.
  - `balashova-paper` and `swatch-paper` are **light** palettes (cream instrument windows, ink text). The SDK colours a switch's captions with the
    same text colour as the values, so `./build.sh` runs `tools/patch_skin.py` after the build to make only the switch captions
    light. It does nothing for dark palettes.
- **Screenshots:** after a build, `./build.sh screens` re-renders `docs/images/screen-*.png` from the built skin. If you
  change defaults, update the `D` table in `tools/render_screens.py` to match.

## Installing on an MPC

**By drive:** copy `build/Soap Box Rocket - VST - NTP-16` into `VST2 Plugins` on a drive (see the
[user guide](USER_GUIDE.md#2-installing)).

**Over the network** (needs the MPC set up as in the user guide, plus its developer mode, which starts the MPC's SSH server;
see the SDK's `docs/install-and-test.md`):

```bash
./build.sh install 192.168.1.50      # replace with your MPC's address
```

This calls the SDK's `tools/mpc_remote.py ... add` with the zip from `dist/`. The wrapper is untested against a real device.
Switch developer mode off again when you are done on a network you do not control.

## Releasing

1. Update the version in `plugin.json` and `src/NTP16.cpp` (`info.version`), and add an entry to `CHANGELOG.md`.
2. `./build.sh` and check for `PASS`.
3. Attach `dist/*.zip` to a GitHub release. `build/`, `dist/` and `.sdk/` are git-ignored on purpose.
