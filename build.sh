#!/usr/bin/env bash
# NTP-16 build helper. Fetches a pinned copy of Akai's MPC Plugin SDK into .sdk/, stages this project into it,
# builds for 32-bit and 64-bit MPCs, runs the SDK's host-simulator checks and packages a zip.
#
#   ./build.sh            build + host-simulator test + package     (outputs: build/, dist/)
#   ./build.sh test       envelope, wave-shape, sub, controller and LFO checks + audio harness (g++)  (WAVs in build/test-audio/)
#   ./build.sh art        regenerate assets/page_*.png              (needs Pillow)
#   ./build.sh tile       regenerate tile/soundsmode.png            (needs Pillow)
#   ./build.sh screens    regenerate docs/images/screen-*.png       (needs Pillow; run a build first)
#   ./build.sh install IP copy dist/*.zip to an MPC over the network (needs MPC developer mode; see docs/BUILDING.md)
#   ./build.sh clean      remove build/, dist/ and .sdk/
#   NO_ENVELOPE_WIDGET=1 ./build.sh   build without the MPC Envelope widget (fallback if the widget misbehaves on hardware)
#   NO_SOUNDS_TILE=1 ./build.sh        build without the Sounds-browser tile (fallback if it misbehaves on hardware)
set -euo pipefail
cd "$(dirname "$0")"

SDK_URL="https://github.com/inmusic-software/mpc-plugin-builder-sdk.git"
SDK_REF="0e1866d2bb7d7527b4a1bde532aa754516bd0544"     # SDK commit this project was built and tested against
SDK=".sdk"; NAME="NTP-16"; FOLDER="Soap Box Rocket - VST - NTP-16"

setup_sdk() {
  if [ ! -d "$SDK/.git" ]; then mkdir -p "$SDK"; git -C "$SDK" init -q; git -C "$SDK" remote add origin "$SDK_URL"; fi
  if [ "$(git -C "$SDK" rev-parse HEAD 2>/dev/null || echo none)" != "$SDK_REF" ]; then
    echo ">> fetching MPC Plugin SDK @ ${SDK_REF:0:10}"
    if ! git -C "$SDK" fetch -q --depth 1 origin "$SDK_REF"; then
      echo "!! could not fetch the pinned SDK commit; using the latest SDK instead (build may differ)"
      git -C "$SDK" fetch -q --depth 1 origin HEAD
    fi
    git -C "$SDK" checkout -q FETCH_HEAD
  fi
}
stage() {
  rm -rf "$SDK/plugins/$NAME"; mkdir -p "$SDK/plugins/$NAME"
  cp -r plugin.json ui.json src assets presets "$SDK/plugins/$NAME/"
}

cmd="${1:-build}"
case "$cmd" in
  build)
    setup_sdk; stage
    (cd "$SDK" && python3 tools/build.py "plugins/$NAME")
    python3 tools/patch_skin.py ui.json "$SDK/plugins/$NAME/build/$FOLDER/Plugin Skins"
    python3 tools/wave_icons.py "$SDK/plugins/$NAME/build/$FOLDER/Plugin Skins"
    if [ -z "${NO_ENVELOPE_WIDGET:-}" ]; then
      python3 tools/add_envelope.py --skin "$SDK/plugins/$NAME/build/$FOLDER/Plugin Skins" --params "$SDK/plugins/$NAME/build/params.json" --style art/envelope_style.json
    else
      echo "NO_ENVELOPE_WIDGET set: building without the MPC Envelope widget (the ENVELOPE page keeps its knobs; the graph area stays blank)"
    fi
    python3 tools/bake_captions.py "$SDK/plugins/$NAME/build/$FOLDER/Plugin Skins"     # captions into the button pictures (separate caption layers drew blank on hardware)
    python3 tools/slot_lights.py "$SDK/plugins/$NAME/build/$FOLDER/Plugin Skins"      # the 16 slot dots follow the Voices knob
    BUILT="$SDK/plugins/$NAME/build/$FOLDER"
    if [ -z "${NO_SOUNDS_TILE:-}" ]; then
      # Sounds > INSTRUMENTS browser: a 270x110 tile, and (optionally) a Default preset so tapping the tile opens the plugin
      mkdir -p "$BUILT/Plugin Skins/browser_images"; cp tile/soundsmode.png "$BUILT/Plugin Skins/browser_images/soundsmode.png"
      if ls tile/*.xpl >/dev/null 2>&1; then mkdir -p "$BUILT/Presets"; cp tile/*.xpl "$BUILT/Presets/"; echo "Sounds tile + preset(s) added"; else echo "Sounds tile added (no tile/*.xpl preset yet: see tile/README.md)"; fi
    else
      echo "NO_SOUNDS_TILE set: building without the Sounds-browser tile"
    fi
    (cd "$SDK" && python3 tools/validate.py "plugins/$NAME/build/$FOLDER" --params "plugins/$NAME/build/params.json")
    NATIVE=$(find "$SDK/plugins/$NAME/build/native" -maxdepth 1 -type f \( -name '*.so' -o -name '*.dylib' -o -name '*.dll' \) | head -1)
    [ -n "$NATIVE" ] || { echo "!! native test build not found"; exit 1; }
    (cd "$SDK" && .sdk-tools/host_sim "plugins/$NAME/build/native/$(basename "$NATIVE")" test --seconds 3 --wav "plugins/$NAME/build/test.wav")
    (cd "$SDK" && python3 tools/package.py "plugins/$NAME")
    rm -rf build dist; mkdir -p build dist
    cp -r "$SDK/plugins/$NAME/build/$FOLDER" build/; cp "$SDK/plugins/$NAME/build/test.wav" build/host-sim-test.wav
    cp "$SDK/plugins/$NAME"/dist/*.zip dist/
    echo; echo "Plugin folder: build/$FOLDER"; echo "Release zip:   $(ls dist/*.zip)" ;;
  test)
    setup_sdk; mkdir -p build
    g++ -O2 -std=c++17 tests/env_test.cpp -o build/env_test && ./build/env_test
    g++ -O2 -std=c++17 tests/wave_test.cpp -o build/wave_test && ./build/wave_test
    g++ -O2 -std=c++17 -I "$SDK/framework" tests/sub_test.cpp -o build/sub_test 2>/dev/null && ./build/sub_test
    g++ -O2 -std=c++17 -I "$SDK/framework" tests/mod_test.cpp -o build/mod_test 2>/dev/null && ./build/mod_test
    g++ -O2 -std=c++17 -I "$SDK/framework" tests/lfo_test.cpp -o build/lfo_test 2>/dev/null && ./build/lfo_test
    g++ -O2 -std=c++17 -I "$SDK/framework" tests/dsp_test.cpp -o build/dsp_test
    ./build/dsp_test build/test-audio ;;
  art)     python3 art/make_art.py ;;
  tile)    python3 art/make_tile.py ;;
  screens) setup_sdk; python3 tools/render_screens.py --skin "build/$FOLDER/Plugin Skins" --assets assets --out docs/images --params "$SDK/plugins/$NAME/build/params.json" ;;
  install)
    [ -n "${2:-}" ] || { echo "usage: ./build.sh install <mpc-ip>"; exit 1; }
    setup_sdk; ZIP=$(ls dist/*.zip | head -1); python3 "$SDK/tools/mpc_remote.py" "$2" add "$ZIP" ;;
  clean)   rm -rf build dist "$SDK" ;;
  *)       sed -n '2,13p' "$0"; exit 1 ;;
esac
