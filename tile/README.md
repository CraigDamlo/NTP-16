# Sounds-browser tile

On an MPC, **Sounds → INSTRUMENTS** shows each plugin as a picture tile. `soundsmode.png` here is NTP-16's tile (270 × 110 px).
`./build.sh` copies it into the built plugin at `Plugin Skins/browser_images/soundsmode.png`.

> **How this is known, and how far to trust it.** The tile mechanism is not part of Akai's SDK documentation. It was worked out
> by the community project [open-mpc/mpc-vst-plugins](https://github.com/open-mpc/mpc-vst-plugins), whose author reports it
> verified on an MPC Key 37 (OS 3.9.1): a plugin folder holding `Plugin Skins/browser_images/soundsmode.png` is drawn as that
> picture, and tapping the tile opens the plugin's preset page, which lists the `.xpl` files in the plugin's `Presets/` folder.
> Without a preset, tapping the tile does nothing. (NTP-16 ships 18 preset files in `Presets/`, made from `presets/presets.json`, so the tile has presets to show.) **This has not been tested with NTP-16 or on a Live III.**

## Making the tile tappable: add a Default preset

A tile with no preset to show does nothing when tapped. The MPC writes presets in its own `.xpl` format, so the safest way to
get a correct file is to let the MPC make it:

1. Install NTP-16, load it on an instrument track, and set it up as you like the **default** sound to be.
2. Use the plugin's **gear icon → Save Preset**, choose a folder (a USB drive is fine) and save it as **`0000-Default`**.
   (The leading `0000` makes it the one MPC loads by default; presets are listed by their numbers.)
3. Copy the resulting `0000-Default.xpl` from the drive into this repository's **`tile/`** folder and run `./build.sh`.
   Any `tile/*.xpl` is copied into the built plugin's `Presets/` folder, so it ships in the zip.
4. Restart the MPC after installing: MPC indexes presets at start-up.

I have not hand-written an `.xpl` because the format is the MPC's own and I could not verify it here.

## Turning it off

`NO_SOUNDS_TILE=1 ./build.sh` builds without the tile and preset, in case it misbehaves on your MPC.

## Changing the picture

Edit `art/make_tile.py` and run `./build.sh tile`. The PNG must stay **270 × 110**.
The logo inside it is the Soap Box Rocket logo and is not MIT licensed: see [../brand/README.md](../brand/README.md).
