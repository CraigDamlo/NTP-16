#!/usr/bin/env python3
"""Post-build: light only as many of the 16 oscillator-slot dots as the Voices knob is set to.

The page art draws 16 dim sockets. This adds 16 lit dots (assets/slot_lit.png), one over each socket, and shows dot k only
while Voices >= k, using the MPC's conditional-visibility handle RangedEnabling (docs/ui-reference.md, 7.4). That handle works on
discrete parameters, so Voices also gets a 16-step "replacementStrings" entry (1 ... 16) for the UI, the same way the switches do.

    python3 tools/slot_lights.py "<built plugin folder>/Plugin Skins"
"""
import json, os, sys
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "art"))
import make_art

VOICES = "Parameter 1"                      # parameter 1 = Voices (the saved-state order is fixed)
N = 16

def handle(k):
    """Dot k+1 shows while the Voices step is k .. N-1. The last dot is a one-step range: on the MPC a range with min = max left it
    dark at 16 voices, so it uses the single-step rule instead (same meaning)."""
    if k == N - 1: return "IndexedEnabling/%d/%d/%s" % (k, N, VOICES)
    return "RangedEnabling/%d/%d/%d/%s" % (k, N - 1, N, VOICES)

def main():
    skin = sys.argv[1].rstrip("/")
    tui = json.load(open(skin + "/TUI.json"))
    tab = next((t for t in tui["pageData"]["tabs"] if t["tabName"] in ("OSC", "FLOW")), None)
    if tab is None: sys.exit("slot_lights: no OSC page found")
    comps = tab["componentDefinition"]["componentsData"]
    if any(c["componentData"]["name"] == "Slot 1 lit" for c in comps): sys.exit("slot_lights: already applied")
    voices = next(c for c in comps if c["componentData"]["name"] == "Voices")
    if voices["handle remapping"]["map"][0]["value"] != VOICES: sys.exit("slot_lights: Voices is not %s any more" % VOICES)
    rs = tui["pageData"].setdefault("replacementStrings", [])
    if not any(r["key"] == VOICES for r in rs): rs.append({"key": VOICES, "value": [str(i) for i in range(1, N + 1)]})
    for k, (cx, cy) in enumerate(make_art.slot_centres()):
        comps.append({"version": 2,
            "componentData": {"version": 1, "name": "Slot %d lit" % (k + 1), "type": "Image",
                              "data": {"version": 2, "imageType": "Regular", "colour": "0", "image": "slot_lit.png"}},
            "handle remapping": {"version": 1, "map": []},
            "bounds": {"version": 2, "acceptsHWFocus": "No", "showWhenDataModelInvalid": "Show", "whenVisible": "Always",
                       "boundsType": "Absolute", "bounds": "%d %d 18 18" % (cx - 9, cy - 9),
                       "additionalInvalidatingHandles": [handle(k)]}})
    open(skin + "/TUI.json", "w").write(json.dumps(tui, indent=4))
    print("slot_lights: %d slot dots follow Voices" % N)

if __name__ == "__main__": main()
