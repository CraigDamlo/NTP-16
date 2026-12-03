# Notices

## Licenses in this repository

| What | License |
|---|---|
| Source code, build scripts, tests, documentation (everything outside `brand/`) | [MIT](LICENSE), © 2026 Soap Box Rocket |
| The Soap Box Rocket name and logo (`brand/`, and the logo as drawn into the plugin's artwork) | **All rights reserved**, © 2026 Soap Box Rocket. See [brand/README.md](brand/README.md) |

The generated panel artwork (`assets/page_flow.png`, `page_ctrl.png`, `page_env.png`) is MIT licensed **except** for the logo
that `page_ctrl.png` contains.

## Third-party material

- **Akai Professional / inMusic MPC Plugin SDK** (MIT, © inMusic Brands, Inc.): the plugin is built against its framework headers,
  and the touch-screen knob, fader and switch artwork comes from its UI kit. The SDK is fetched at build time by `build.sh`
  and is not stored in this repository.
- **DejaVu fonts** (used by `art/make_art.py` to draw the panel artwork): Bitstream Vera / DejaVu license, free to use and
  redistribute. The text in the on-screen controls is drawn by the MPC in its own font.

## Inspiration (no code, firmware or artwork used)

- The idea of a many-voice DCO oscillator stack, as in hardware such as Supercritical Synthesizers' Demon Core Oscillator. NTP-16
  was written from public descriptions of that general behaviour. It is not affiliated with or endorsed by Supercritical Synthesizers.
- Some of the optional colour palettes were inspired by the colours in illustrations and colorway cards by the architect and
  designer Galina Balashova. No artwork was copied; only a handful of colours were sampled.

## Trademarks and affiliation

"Akai", "Akai Professional", "inMusic" and "MPC" are trademarks of their respective owners and are used only to describe
compatibility. NTP-16 is not affiliated with or endorsed by Akai Professional or inMusic.

## Warranty

Third-party plugins are not supported by Akai / inMusic, and a faulty plugin can freeze or crash the MPC. See the "AS IS"
warranty disclaimer in [LICENSE](LICENSE), and save your work often.
