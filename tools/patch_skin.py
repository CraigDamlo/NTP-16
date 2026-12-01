#!/usr/bin/env python3
"""Post-build fix-up for LIGHT palettes: make the switch captions light.

The SDK colours a switch's captions (Unison / Octaves / Fifths ...) with the same "text" colour as the value text.
On a light palette that colour is dark ink, which is right for text on the cream instrument windows but unreadable on
the dark segment buttons. This script recolours only the segment captions. It does nothing for dark palettes.

    python3 tools/patch_skin.py ui.json "<built plugin folder>/Plugin Skins"
"""
import json, re, sys

def lum(argb):
    r, g, b = (int(argb[i:i + 2], 16) for i in (2, 4, 6))
    return 0.2126 * r + 0.7152 * g + 0.0722 * b

def walk(o, hits):
    if isinstance(o, dict):
        if re.search(r" seg \d+$", str(o.get("name", ""))) and o.get("type") == "Label":
            ts = o.get("data", {}).get("textStyle")
            if ts: ts["colour"] = "fff4f2e6"; hits.append(o["name"])
        for v in o.values(): walk(v, hits)
    elif isinstance(o, list):
        for v in o: walk(v, hits)

def main():
    ui = json.load(open(sys.argv[1])); style = ui.get("style", {})
    if "text" not in style or "background" not in style or lum(style["text"]) >= lum(style["background"]):
        print("patch_skin: dark palette, nothing to do"); return
    path = sys.argv[2].rstrip("/") + "/TUI.json"; tui = json.load(open(path)); hits = []
    walk(tui, hits)
    open(path, "w").write(json.dumps(tui, indent=4))
    print("patch_skin: light palette, recoloured %d switch captions" % len(hits))

if __name__ == "__main__": main()
