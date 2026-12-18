#!/usr/bin/env python3
"""Render mock-ups of the NTP-16 touch-screen pages from the generated skin files.

These are NOT device captures. They are composed from the real skin data (TUI.json layout, the knob / fader /
switch film strips and the panel art) with the factory-default values filled in. Differences on the MPC: the
host draws text in its own font, and shows a focus outline around the Q-Link column you touch.

    python3 tools/render_screens.py --skin "build/Soap Box Rocket - VST - NTP-16/Plugin Skins" \
                                    --assets assets --out docs/images

The ENVELOPE page's graph is a stand-in for the MPC's Envelope widget. Needs Pillow and the Liberation Sans Narrow font
(falls back to DejaVu Sans Condensed).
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
D = {0: ((-3 + 40) / 46, "-3.0 dB", None), 1: ((8 - 1) / 15, "8", None), 2: (0, "Unison", 0), 3: ((3 - 1) / 5, "3", None),
     4: ((4 - 1) / 7, "4", None), 5: (.5, "0 st", None), 6: (.5, "0 ct", None), 7: (2 / 3, "Saw", None), 8: ((50 - 5) / 90, "50%", None),
     9: (.3, "30%", None), 10: (0, "Even", 0), 11: (.15, "15%", None), 12: (0, "0%", None), 13: (.5, "50%", None),
     14: (2 / 24, "2 st", None), 15: (.5, "Note", 1), 16: (lg(1, .05, 20), "1.00 Hz", None), 17: (0, "0%", None),
     18: (0, "0%", None), 19: (lg(1, .25, 8), "1.0x", None), 20: (lg(5, 1, 5000), "5 ms", None), 21: (lg(300, 1, 5000), "300 ms", None),
     22: (.8, "80%", None), 23: (lg(250, 1, 5000), "250 ms", None),
     24: ((30 + 100) / 200, "30%", None), 25: ((60 + 100) / 200, "60%", None), 26: ((60 + 100) / 200, "60%", None),
     27: (0, "0%", None), 28: (0, "-1 Oct", 0),
     29: (0, "Off", None), 30: (.5, "0%", None), 31: (0, "Off", None), 32: (.5, "0%", None),
     49: (0, "Free", 0)}
for _n in range(4):                      # the four LFOs: Dest, Shape, Speed (2 Hz), Depth
    D.update({33 + 4 * _n: (0, "Off", None), 34 + 4 * _n: (0, "Sine", 0), 35 + 4 * _n: (lg(2, .05, 20), "2.00", None), 36 + 4 * _n: (.5, "0.0", None)})

def text(d, box, s, style):
    x, y, w, h = box; f = F(style["font"]["height"]); col = rgba(style["colour"]); j = style["justification"]
    tw = d.textlength(s, font=f)
    tx = x + (w - tw) / 2 if "horizontallyCentred" in j else (x + w - tw if j == "right" else x)
    d.text((tx, y + h / 2), s, font=f, fill=col, anchor="lm")

def shape(p, c):                         # keep in step with src/shaped_env.h
    k = 9.0 * abs(c)
    if k < 1e-3: return p
    den = 1 - math.exp(-k)
    return (1 - math.exp(-k * p)) / den if c > 0 else (math.exp(-k * (1 - p)) - math.exp(-k)) / den

def draw_envelope_mock(img, bounds, data):
    """A stand-in for the MPC's Envelope widget, using the colours the skin gives it. The real widget is drawn by the MPC
    and will differ in detail (handle size, how stage widths are laid out, curve drawing)."""
    x, y, w, h = bounds; d = ImageDraw.Draw(img); col = lambda k: rgba(data[k])
    d.rectangle([x, y, x + w, y + h], fill=col("backgroundColour"))
    px0, py0, px1, py1 = x + 26, y + 30, x + w - 22, y + h - 30
    for k in range(5): d.line([(px0, py1 - (py1 - py0) * k / 4), (px1, py1 - (py1 - py0) * k / 4)], fill=col("scaleColour"))
    an, dn, sn, rn = D[20][0], D[21][0], D[22][0], D[23][0]; ca, cd, cr = (D[i][0] * 2 - 1 for i in (24, 25, 26)); W = px1 - px0
    wa, wd, ws, wr = W * .22 * (.15 + .85 * an), W * .26 * (.15 + .85 * dn), W * .20, W * .32 * (.15 + .85 * rn)
    x0 = px0 + W * .04; sy = py1 - (py1 - py0) * sn
    pts = [(x0, py1), (x0 + wa, py0)]; pts.append((pts[1][0] + wd, sy)); pts.append((pts[2][0] + ws, sy)); pts.append((pts[3][0] + wr, py1))
    def seg(a, b, c, n=40): return [(a[0] + (b[0] - a[0]) * i / n, a[1] + (b[1] - a[1]) * shape(i / n, c)) for i in range(n + 1)]
    curve = seg(pts[0], pts[1], ca) + seg(pts[1], pts[2], cd)[1:] + [pts[3]] + seg(pts[3], pts[4], cr)[1:]
    lay = Image.new("RGBA", img.size, (0, 0, 0, 0)); ImageDraw.Draw(lay).polygon(curve + [(pts[4][0], py1), (pts[0][0], py1)], fill=col("fillColour")); img.alpha_composite(lay)
    d.line(curve, fill=col("lineColour"), width=data.get("lineWidth", 3), joint="curve")
    for a, b, c in ((pts[0], pts[1], ca), (pts[1], pts[2], cd), (pts[3], pts[4], cr)):          # shape handles (diamonds)
        mx, my = a[0] + (b[0] - a[0]) / 2, a[1] + (b[1] - a[1]) * shape(.5, c)
        d.polygon([(mx, my - 6), (mx + 6, my), (mx, my + 6), (mx - 6, my)], fill=col("handleFillColour"), outline=col("handleLineColour"))
    r = data.get("handleWidth", 18) // 2
    for p_ in pts[1:]: d.ellipse([p_[0] - r, p_[1] - r, p_[0] + r, p_[1] + r], fill=col("handleFillColour"), outline=col("handleLineColour"), width=2)

def render(tab, defs, film, art, out):
    img = Image.open(art).convert("RGBA"); d = ImageDraw.Draw(img)
    for c in tab["componentDefinition"]["componentsData"]:
        cd = c["componentData"]; ty = cd["type"]; bx, by, bw, bh = [int(v) for v in c["bounds"]["bounds"].split()]
        if ty == "Label": text(d, (bx, by, bw, bh), cd["data"]["text"], cd["data"]["textStyle"]); continue
        if ty == "Envelope": draw_envelope_mock(img, (bx, by, bw, bh), cd["data"]); continue
        if ty == "Image":                                    # the slot dots: shown while the default Voices reaches them
            show = True
            for h in c["bounds"].get("additionalInvalidatingHandles", []):
                kind, *a = h.split("/")
                if kind == "IndexedEnabling":
                    i, num = int(a[0]), int(a[1]); step = round(D[int(a[2].split()[-1])][0] * (num - 1)); show = show and step == i
                if kind == "RangedEnabling":
                    lo, hi, num = int(a[0]), int(a[1]), int(a[2]); step = round(D[int(a[3].split()[-1])][0] * (num - 1)); show = show and lo <= step <= hi
            if show and cd["data"]["image"] in film: img.alpha_composite(film[cd["data"]["image"]], (bx, by))
            continue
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

def check_defaults(params_json):
    """Fail loudly if the readout table D disagrees with the plugin's real parameter defaults (built params.json)."""
    params = json.load(open(params_json))["params"]; bad = []
    for q in params:
        i = q["index"]
        if i not in D: bad.append("parameter %d (%s) has no entry in D" % (i, q["name"]))
        elif abs(D[i][0] - q["default"]) > 0.006: bad.append("parameter %d (%s): screenshot %.3f, plugin default %.3f" % (i, q["name"], D[i][0], q["default"]))
    if bad: raise SystemExit("render_screens: the table D is out of step with the plugin:\n  " + "\n  ".join(bad))

def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--skin", required=True, help='the built "Plugin Skins" folder'); ap.add_argument("--assets", default="assets")
    ap.add_argument("--out", default="docs/images"); ap.add_argument("--params", help="built params.json: check the default readouts against it"); a = ap.parse_args()
    if a.params: check_defaults(a.params)
    t = json.load(open(os.path.join(a.skin, "TUI.json")))["pageData"]
    defs = {x["key"]: x["value"]["componentsData"] for x in t["componentDefinitions"]["localComponentDefinitions"]}
    film = {n: Image.open(os.path.join(a.skin, n)).convert("RGBA") for n in os.listdir(a.skin) if n.endswith(".png")}
    os.makedirs(a.out, exist_ok=True)
    for tab, art, name in zip(t["tabs"], ("page_flow.png", "page_ctrl.png", "page_env.png", "page_lfo.png"), ("screen-flow.png", "screen-control.png", "screen-envelope.png", "screen-lfo.png")):
        render(tab, defs, film, os.path.join(a.assets, art), os.path.join(a.out, name))

if __name__ == "__main__": main()
