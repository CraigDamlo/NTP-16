#!/usr/bin/env python3
"""Post-build: replace the LFO Shape text captions (Sine / Tri / Saw / Sqr) with waveform pictures.

    python3 tools/wave_icons.py "<built plugin folder>/Plugin Skins"
"""
import json, math, re, sys
from PIL import Image, ImageDraw

def icon(k, path, s=4):
    w = 56 * s
    im = Image.new("RGBA", (w, w)); d = ImageDraw.Draw(im)
    x0, x1, mid, amp = 12 * s, 44 * s, 28 * s, 11 * s
    X = lambda t: x0 + t * (x1 - x0)
    Y = lambda v: mid - v * amp
    if k == 0:   pts = [(i / 64, math.sin(2 * math.pi * i / 64)) for i in range(65)]
    elif k == 1: pts = [(0, 0), (.25, 1), (.75, -1), (1, 0)]
    elif k == 2: pts = [(0, -1), (.5, 1), (.5, -1), (1, 1)]
    else:        pts = [(0, -1), (0, 1), (.5, 1), (.5, -1), (1, -1), (1, 1)]
    d.line([(X(t), Y(v)) for t, v in pts], fill=(236, 227, 198, 255), width=3 * s, joint="curve")
    im.resize((56, 56), Image.LANCZOS).save(path)

def walk(o, hits):
    if isinstance(o, dict):
        m = re.fullmatch(r"LFO\d Shape seg (\d)", str(o.get("name", "")))
        if m and o.get("type") == "Label":
            o["type"] = "Image"
            o["data"] = {"version": 2, "imageType": "Regular", "colour": "0", "image": "lfo_wave_%s.png" % m.group(1)}
            hits.append(o["name"])
        for v in o.values(): walk(v, hits)
    elif isinstance(o, list):
        for v in o: walk(v, hits)

def main():
    skin = sys.argv[1].rstrip("/")
    tui = json.load(open(skin + "/TUI.json")); hits = []
    walk(tui, hits)
    if len(hits) != 16: sys.exit("wave_icons: expected 16 LFO shape captions, found %d" % len(hits))
    for k in range(4): icon(k, "%s/lfo_wave_%d.png" % (skin, k))
    open(skin + "/TUI.json", "w").write(json.dumps(tui, indent=4))
    print("wave_icons: waveform pictures on %d buttons" % len(hits))

if __name__ == "__main__": main()
