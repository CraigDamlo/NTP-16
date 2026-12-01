# Building and developing

## Requirements

- `git` and `python3` (3.8 or newer)
- Internet access on the first build: it fetches a pinned copy of Akai's
  [MPC Plugin SDK](https://github.com/inmusic-software/mpc-plugin-builder-sdk) into `.sdk/`, and the SDK's build tool sets up its
  cross-compiler. If that step fails, see the SDK's own `docs/building.md`.
- For `./build.sh test`: a C++17 compiler (`g++`)
- For `./build.sh art` and `./build.sh screens`: [Pillow](https://python-pillow.org/) (`pip install pillow`) and the DejaVu and
  Liberation fonts (on Debian/Ubuntu: `fonts-dejavu-core fonts-liberation`)

## Build, test, package

```bash
./build.sh
```

This stages the project into the SDK, builds for 32-bit ARM (`ntp-16-arm32.so`) and 64-bit ARM (`ntp-16-arm64.so`) plus a
native test build, runs the SDK host simulator, and packages everything. Outputs:

```
build/Soap Box Rocket - VST - NTP-16/    the folder to copy to the MPC
build/host-sim-test.wav                  3 seconds rendered by the host simulator
dist/ntp-16-1.0.0-mpc.zip                the release zip (includes INSTALL.txt)
```

The simulator ends with `Result: PASS (19 passed, 0 warnings, 0 failures)`. Fix every failure before putting anything on an
MPC, which has no crash protection for plugins.

### SDK version

`build.sh` pins the SDK commit it was developed against (`SDK_REF`). To try a newer SDK, change `SDK_REF` and re-run;
re-run the tests before trusting the result.

## DSP test harness

```bash
./build.sh test
```

Compiles `tests/dsp_test.cpp` (which includes `src/NTP16.cpp` directly), renders six scenarios and prints peak, DC and CPU per
block. WAV files land in `build/test-audio/` so you can listen to them.

## Changing the plugin

- **Engine and parameters:** `src/NTP16.cpp`. **Append new parameters at the end** (the order is saved in projects) and add
  them to the factory programs by index.
- **Layout:** `ui.json`. Each page is a 4 × 4 grid in reading order (row by row), grouped into Q-Link **columns**. Use the
  parameter's display name, as in the code. See the SDK's `docs/ui-guide.md`.
- **Artwork and colours:** `art/make_art.py` draws the panel art. It draws only in the free strips around the control cells so
  nothing covers a knob. The generated PNGs in `assets/` are committed, so ordinary builds do not need Pillow.
  - Switch colour palette (art **and** the knob accent colour in `ui.json`) with one command, then rebuild:
    `python3 art/make_art.py --palette cosmodrome --write-ui && ./build.sh && ./build.sh screens`
  - Palettes: `swatch-night` (default), `olive`, `mimic`, `cosmodrome`, `uranium`, `hazard`, `balashova-night`, `balashova-paper`, `swatch-paper`. Add your own
    in the `PALETTES` table. See the comparison in `docs/images/palette-options.png`.
  - `swatch-*` are drawn from the colours on a 1976 Soviet artificial-leather colorway card signed by Balashova, and add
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
