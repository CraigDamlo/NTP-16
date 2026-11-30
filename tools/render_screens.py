#!/usr/bin/env python3
"""Render mock-ups of the NTP-16 touch-screen pages from the generated skin files.

These are NOT device captures. They are composed from the real skin data (TUI.json layout, the knob / fader /
switch film strips and the panel art) with the factory-default values filled in. Differences on the MPC: the
host draws text in its own font, and shows a focus outline around the Q-Link column you touch.

    python3 tools/render_screens.py --skin "build/Soap Box Rocket - VST - NTP-16/Plugin Skins" \
                                    --assets assets --out docs/images

Needs Pillow and the Liberation Sans Narrow font (falls back to DejaVu Sans Condensed).
"""
import argparse, json, math, os
from PIL import Image, ImageDraw, ImageFont

FONTS = ["/usr/share/fonts/truetype/liberation/LiberationSansNarrow-Regular.ttf",
         "/usr/share/fonts/truetype/dejavu/DejaVuSansCondensed.ttf",
         "/Library/Fonts/Arial Narrow.ttf", "C:/Windows/Fonts/arialn.ttf"]
def pick_font():
    for f in FONTS:
        if os.path.exists(f): return f
    raise SystemExit("No suitable font found; edit FONTS in tools/render_screens.py")
FONT = pick_font()
def F(h): return ImageFont.truetype(FONT, int(h * 1.05))
def rgba(s): s = s.lstrip('#'); return (int(s[2:4], 16), int(s[4:6], 16), int(s[6:8], 16), int(s[0:2], 16))
lg = lambda v, lo, hi: math.log(v / lo) / math.log(hi / lo)

# parameter index -> (normalised value, display text, selected segment for switches), at the factory defaults.
# Keep in step with src/NTP16.cpp.
D = {0: ((-6 + 40) / 46, "-6.0 dB", None), 1: ((8 - 1) / 15, "8", None), 2: (0, "Unison", 0), 3: ((3 - 1) / 5, "3", None),
     4: ((4 - 1) / 7, "4", None), 5: (.5, "0 st", None), 6: (.5, "0 ct", None), 7: (0, "0%", None), 8: ((50 - 5) / 90, "50%", None),
     9: (.3, "30%", None), 10: (0, "Even", 0), 11: (.15, "15%", None), 12: (0, "0%", None), 13: (.5, "50%", None),
     14: (2 / 24, "2 st", None), 15: (.5, "Note", 1), 16: (lg(1, .05, 20), "1.00 Hz", None), 17: (0, "0%", None),
     18: (0, "0%", None), 19: (lg(1, .25, 8), "1.0x", None), 20: (lg(5, 1, 5000), "5 ms", None), 21: (lg(300, 1, 5000), "300 ms", None),
     22: (.8, "80%", None), 23: (lg(250, 1, 5000), "250 ms", None)}

def text(d, box, s, style):
    x, y, w, h = box; f = F(style["font"]["height"]); col = rgba(style["colour"]); j = style["justification"]
    tw = d.textlength(s, font=f)
    tx = x + (w - tw) / 2 if "horizontallyCentred" in j else (x + w - tw if j == "right" else x)
    d.text((tx, y + h / 2), s, font=f, fill=col, anchor="lm")

def render(tab, defs, film, art, out):
    img = Image.open(art).convert("RGBA"); d = ImageDraw.Draw(img)
    for c in tab["componentDefinition"]["componentsData"]:
        cd = c["componentData"]; ty = cd["type"]; bx, by, bw, bh = [int(v) for v in c["bounds"]["bounds"].split()]
        if ty == "Label": text(d, (bx, by, bw, bh), cd["data"]["text"], cd["data"]["textStyle"]); continue
        if ty not in defs: continue
        remap = c["handle remapping"]["map"]; idx = int(remap[0]["value"].split()[-1]) if remap else None
        norm, disp, sel = D.get(idx, (0, "", None))
        for sub in defs[ty]:
            s = sub["componentData"]; sb = [int(v) for v in sub["bounds"]["bounds"].split()]; st = s["type"]; sd = s["data"]
            x, y, w, h = bx + sb[0], by + sb[1], sb[2], sb[3]
            if st == "Knob":
                strip = film[sd["filmStrip"]]; n = sd["numFrames"]; i = round(norm * (n - 1)); fh = strip.height // n
                img.alpha_composite(strip.crop((0, i * fh, strip.width, (i + 1) * fh)), (x, y))
            elif st == "Label":
                text(d, (x, y, w, h), cd["name"] if sd.get("type") == "Name" else disp, sd["textStyle"])
            elif st == "Button":
                img.alpha_composite(film[sd["onImage" if sel == sd["buttonId"] else "offImage"]], (x, y))
    img.convert("RGB").save(out); print("wrote", out)

def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--skin", required=True, help='the built "Plugin Skins" folder'); ap.add_argument("--assets", default="assets")
    ap.add_argument("--out", default="docs/images"); a = ap.parse_args()
    t = json.load(open(os.path.join(a.skin, "TUI.json")))["pageData"]
    defs = {x["key"]: x["value"]["componentsData"] for x in t["componentDefinitions"]["localComponentDefinitions"]}
    film = {n: Image.open(os.path.join(a.skin, n)).convert("RGBA") for n in os.listdir(a.skin) if n.endswith(".png")}
    os.makedirs(a.out, exist_ok=True)
    render(t["tabs"][0], defs, film, os.path.join(a.assets, "page_flow.png"), os.path.join(a.out, "screen-flow.png"))
    render(t["tabs"][1], defs, film, os.path.join(a.assets, "page_ctrl.png"), os.path.join(a.out, "screen-control.png"))

if __name__ == "__main__": main()
