#!/usr/bin/env python3
"""Post-build step: add the MPC's native Envelope widget to the ENVELOPE page of the generated skin.

The SDK's ui.json generator cannot produce an Envelope, so this script inserts one into TUI.json after the build.
It draws an ADSR curve with a draggable handle per stage, bound to the Attack, Decay, Sustain and Release parameters,
plus a shape handle per curved stage, bound to Atk Curve, Dec Curve and Rel Curve. Because the handles and the Q-Link
knobs are bound to the same parameters, dragging a handle turns the knob and turning a knob moves the handle.

    python3 tools/add_envelope.py --skin "<built folder>/Plugin Skins" --params <build/params.json> --style art/envelope_style.json

NOTE: the Envelope widget is documented by the SDK as "advanced; test on hardware". Nothing here can be verified
without an MPC. If the page fails to load, check the stage-handle keys below first.
"""
import argparse, json, sys

BOUNDS = "689 53 566 524"      # keep in step with ENV_BOX in art/make_art.py (the artwork leaves this rectangle clear)
TAB = "ENVELOPE"

def build(style, idx):
    p = lambda name: "Parameter %d" % idx[name]
    return {                                                    # key order follows the SDK's documented ADSR example
        "version": 1, "envelopeType": "ADSR", "envelopeStyle": "WithoutHeader", "envelopeName": "ENVELOPE",
        "backgroundColour": style["background"], "scaleColour": style["scale"], "lineColour": style["line"],
        "fillColour": style["fill"], "highlightColour": style["highlight"], "lineWidth": 3,
        "handleWidth": 18, "handleHeight": 18, "handleShape": "Circle", "handleLineWidth": 2,
        "handleLineColour": style["handleLine"], "handleFillColour": style["handleFill"], "handleTextColour": style["handleText"],
        "handleLineWidthOnPressed": 2, "handleLineColourOnPressed": style["handleLine"],
        "handleFillColourOnPressed": style["pressedFill"], "handleTextColourOnPressed": style["handleText"],
        "handleArrowLineColourOnPressed": style["handleLine"], "handleArrowFillColourOnPressed": style["pressedFill"],
        "attackHandle": p("Attack"), "decayHandle": p("Decay"), "sustainHandle": p("Sustain"), "releaseHandle": p("Release"),
        "attackShapeHandle": p("Atk Curve"), "decayShapeHandle": p("Dec Curve"), "releaseShapeHandle": p("Rel Curve"),
        "forceHideShapeHandles": False, "forceCurveShape": 0.5, "curveType": "Exponential"}

def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--skin", required=True); ap.add_argument("--params", required=True); ap.add_argument("--style", required=True)
    a = ap.parse_args()
    params = json.load(open(a.params))["params"]; idx = {q["name"]: q["index"] for q in params}
    need = ["Attack", "Decay", "Sustain", "Release", "Atk Curve", "Dec Curve", "Rel Curve"]
    missing = [n for n in need if n not in idx]
    if missing: sys.exit("add_envelope: parameters not found: %s" % ", ".join(missing))
    path = a.skin.rstrip("/") + "/TUI.json"; tui = json.load(open(path)); style = json.load(open(a.style))
    tab = next((t for t in tui["pageData"]["tabs"] if t.get("tabName") == TAB), None)
    if tab is None: sys.exit('add_envelope: no tab named "%s" in TUI.json' % TAB)
    comps = tab["componentDefinition"]["componentsData"]
    comps[:] = [c for c in comps if c["componentData"].get("name") != "Envelope"]      # idempotent
    comps.append({"version": 2,
                  "componentData": {"version": 1, "name": "Envelope", "type": "Envelope", "data": build(style, idx)},
                  "handle remapping": {"version": 1, "map": []},
                  "bounds": {"version": 1, "acceptsHWFocus": "No", "showWhenDataModelInvalid": "Hide", "whenVisible": "Always",
                             "boundsType": "Absolute", "bounds": BOUNDS}})
    open(path, "w").write(json.dumps(tui, indent=4)); print("add_envelope: Envelope widget added to the %s page" % TAB)

if __name__ == "__main__": main()
