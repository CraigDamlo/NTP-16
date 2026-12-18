#!/usr/bin/env python3
"""NTP-16 touch-screen art: a clean, flat layout.

Four pages (OSC, CONTROL, ENVELOPE, LFO), four columns each; every column is one Q-Link group. The look is flat on purpose:
a dark ground, thin column lines, a coloured tab and title per column, and a warning strip along the bottom edge.

    python3 art/make_art.py                                 # regenerate assets/page_*.png in the current palette
    python3 art/make_art.py --palette cosmodrome --write-ui # switch palette: art AND ui.json (kit accent + style)
    python3 art/make_art.py --list                          # show the palettes

Needs Pillow. Geometry (generator's column layout, 1280x628 touch area):
  control cells 278x107 at x = 23/343/663/983, y = 45/196/346/497
  column plates x = 13/333/653/973 (w 298), y 35..614; the 22 px gaps between plates carry the pipes
"""
import argparse, json, math, os, random
from PIL import Image, ImageDraw, ImageFilter, ImageFont

W, H = 1280, 628
COLX, PLX, PLW = [23, 343, 663, 983], [13, 333, 653, 973], 298
ROWY, CW, CH = [45, 196, 346, 497], 278, 107
PY0, PY1, PIPE_Y = 35, 614, 324
HERE = os.path.dirname(os.path.abspath(__file__))
FD = "/usr/share/fonts/truetype/dejavu/"
BOLD = lambda s: ImageFont.truetype(FD + "DejaVuSansCondensed-Bold.ttf", s)
MONO = lambda s: ImageFont.truetype(FD + "DejaVuSansMono-Bold.ttf", s)

# name: (title, background, plate, text, muted, accent, cold pipe, hot pipe, fuel glow)
PALETTES = {
    "olive":     ("Olive Drab & Signal Red",   "1f221b", "272a22", "e9dcb0", "7b7860", "e0552a", "6f9fad", "e0552a", "f08a3c"),
    "mimic":     ("Mimic Panel: Green & Amber", "1a211e", "222b27", "d8e4d2", "768a7c", "f2a52b", "5fb8a0", "f2a52b", "ffc84a"),
    "cosmodrome": ("Cosmodrome: Steel Blue & Crimson", "151c26", "1d2633", "e8e6dc", "7d8b9d", "d93a32", "62a8d8", "d93a32", "ff7a4a"),
    "uranium":   ("Uranium Green on Graphite", "151715", "1e211d", "dde6d0", "7a8272", "9adc3a", "589aa8", "9adc3a", "b8ff4a"),
    "hazard":    ("Concrete & Hazard Yellow",  "242320", "2e2d29", "eee8d8", "8a867a", "f2c21b", "7fa3b0", "e87a1e", "ffd040"),
    # Inspired by Galina Balashova's Soviet space-station illustrations (mint paper, cream modules, olive shadow, one red).
    "balashova-night": ("Balashova Night: Mint on Deep Teal", "172624", "203431", "dedec6", "86ab9f", "d9503f", "8dc0ae", "d9503f", "e6b450"),
    # Light palette: extra fields are the instrument-window colour and the ink (text) colour.
    # From Balashova's 1976 artificial-leather colorway card: slate and grey, jade, powder blue, pale yellow, terracotta on cream.
    # The default: slate base from the colorway card, with the Soap Box Rocket logo's own red, cyan and yellow.
    "logo-red":        ("Logo Red: Slate, Red & Cyan", "161a1b", "1f2627", "ece3c6", "8c9c99", "e8404c", "3cc4dc", "e8404c", "ffe03a"),
    "swatch-night":    ("Swatch Card Night: Slate & Terracotta", "161a1b", "1f2627", "ece3c6", "8c9c99", "d9794a", "86a9b3", "d9794a", "ecca6a"),
    "swatch-paper":    ("Swatch Card Paper: Slate & Cream",      "9aa5a4", "b4bcba", "ece3c6", "5c6663", "b4532b", "5f8f9c", "b4532b", "d9a03c", "eee6cb", "34302a"),
    "balashova-paper": ("Balashova Paper: Mint & Cream",      "86b9a8", "9ccab6", "dedec6", "55664d", "b8322d", "3f7f86", "b8322d", "d9822b", "e4e4cf", "2d3222"),
}
# Optional per-column stage colours (jade, powder blue, pale yellow, terracotta: the colorway card's swatches).
PALETTE_COLS = {"logo-red": ["3cc4dc", "ffb454", "ffe03a", "e8404c"], "swatch-night": ["6cc2a2", "8fb8c4", "eacd78", "d9794a"], "swatch-paper": ["4f9c82", "6f9aa8", "d6b04a", "b4532b"]}
DEFAULT_PALETTE = "logo-red"
CURRENT = None   # set by set_palette()

def hexc(s): return tuple(int(s[i:i + 2], 16) for i in (0, 2, 4))
def mix(a, b, t): return tuple(int(a[i] + (b[i] - a[i]) * t) for i in range(3))

def set_palette(key):
    global BG, PLATE, CREAM, MUTED, ACCENT, COLD, HOT, GLOW, DARK, DARKP, EDGE, SEAM, RIV, RIVHI, HEADER, HMUTED
    global WTXT, WMUTED, WEDGE, GRID, LIGHT, INK, NPF, ACCL, COLS, CURRENT
    title, bg, plate, text, muted, accent, cold, hot, glow, *extra = PALETTES[key]
    BG, PLATE, CREAM, MUTED, ACCENT, COLD, HOT, GLOW = map(hexc, (bg, plate, text, muted, accent, cold, hot, glow))
    LIGHT = bool(extra); COLS = [hexc(c) for c in PALETTE_COLS.get(key, [])]
    if LIGHT:                                    # light mode: cream instrument windows, ink text, dark header and nameplate
        win, ink = map(hexc, extra); INK = ink
        DARK, DARKP = ink, win
        EDGE, SEAM = mix(PLATE, ink, 0.45), mix(PLATE, (255, 255, 255), 0.35)
        RIV, RIVHI = mix(PLATE, ink, 0.30), mix(PLATE, (255, 255, 255), 0.65)
        HEADER = mix(ink, BG, 0.10); HMUTED = mix(CREAM, HEADER, 0.45)
        WTXT, WMUTED, WEDGE = ink, MUTED, mix(PLATE, ink, 0.40)
        GRID = ink + (16,); NPF = mix(ink, BG, 0.18); ACCL = mix(ACCENT, CREAM, 0.35)     # accent for use on the dark header / nameplate
    else:
        INK = CREAM
        DARK, DARKP = mix(BG, (0, 0, 0), 0.65), mix(BG, (0, 0, 0), 0.35)
        EDGE, SEAM = mix(PLATE, CREAM, 0.22), mix(PLATE, CREAM, 0.12)
        RIV, RIVHI = mix(PLATE, CREAM, 0.20), mix(PLATE, CREAM, 0.48)
        HEADER = mix(BG, CREAM, 0.07); HMUTED = MUTED
        WTXT, WMUTED, WEDGE = CREAM, MUTED, mix(PLATE, CREAM, 0.26)
        GRID = CREAM + (9,); NPF = mix(PLATE, CREAM, 0.07); ACCL = ACCENT
    CURRENT = key

def ui_style(key):
    _, bg, plate, text, muted, accent, cold, hot, glow, *extra = PALETTES[key]
    label = extra[1] if extra else text          # light palettes use the ink colour for text inside the windows
    return {"kit": {"theme": "amber", "accent": "ff" + accent},
            "style": {"background": "ff" + bg, "accent": "ff" + accent, "text": "ff" + label, "muted": "ff" + muted}}

PLATE_CREAM, PLATE_INK = (0xec, 0xe3, 0xc6), (0x23, 0x27, 0x28)

def over(img, layer): img.alpha_composite(layer)
def new_layer(): return Image.new("RGBA", (W, H), (0, 0, 0, 0))
def tab_colour(i): return COLS[i] if COLS else ACCENT
def base(): return Image.new("RGBA", (W, H), BG + (255,))

def stencil(img, xy, text, f, fill=None, anchor="la", cut=None):
    d = ImageDraw.Draw(img); d.text(xy, text, font=f, fill=fill or CREAM, anchor=anchor)
    bb = d.textbbox(xy, text, font=f, anchor=anchor); h = bb[3] - bb[1]
    for fr in (0.34, 0.68):
        y = int(bb[1] + h * fr); d.line([(bb[0] - 1, y), (bb[2] + 1, y)], fill=cut or BG, width=1)

def stripes(w, h, stripe=8):
    layer = Image.new("RGBA", (w, h), DARK + (255,)); ld = ImageDraw.Draw(layer)
    for i in range(-h, w + h, stripe * 2): ld.polygon([(i, h), (i + stripe, h), (i + stripe + h, 0), (i + h, 0)], fill=ACCENT + (255,))
    return layer

def bottom_rail(img):
    img.paste(stripes(W, 12), (0, 616)); ImageDraw.Draw(img).line([(0, 615), (W, 615)], fill=DARK)

def header(img, titles, span=None):
    """Slim title band: a coloured tab and a name for each column. span = (column index, title) for a title over a wide area."""
    d = ImageDraw.Draw(img); d.rectangle([0, 0, W, 33], fill=HEADER); d.line([(0, 33), (W, 33)], fill=mix(HEADER, CREAM, 0.18), width=1)
    items = [(i, t) for i, t in enumerate(titles) if t] + ([span] if span else [])
    for i, txt in items:
        x = PLX[i] + 10
        d.rectangle([x, 10, x + 4, 23], fill=tab_colour(i)); d.text((x + 12, 17), txt, font=BOLD(15), fill=CREAM, anchor="lm")

def columns(img, normal, wide_tab=False):
    """A coloured bar at the top of each column and a thin rule between columns. `normal` columns, then (optionally) one wide area."""
    d = ImageDraw.Draw(img)
    for i in range(normal): d.rectangle([PLX[i] + 14, PY0, PLX[i] + PLW - 15, PY0 + 3], fill=tab_colour(i))
    if wide_tab: d.rectangle([PLX[normal] + 14, PY0, 1256, PY0 + 3], fill=tab_colour(normal))
    areas = 4 if normal >= 3 else 3                                  # OSC and CONTROL have four columns; ENVELOPE ends in one wide area
    for i in range(areas - 1):
        x = (PLX[i] + PLW + PLX[i + 1]) // 2
        d.line([(x, 44), (x, 598)], fill=mix(BG, CREAM, 0.14), width=1)

SLOT_COL, SLOT_ROW = 2, 3                                            # the slot lights sit in column 3, row 4 of the OSC page

def slot_centres():
    """Centres (page pixels) of the 16 slots, slot 1 first: two rows of eight."""
    x, y = COLX[SLOT_COL], ROWY[SLOT_ROW]
    return [(x + 23 + c * 33, y + 34 + r * 30) for r in range(2) for c in range(8)]

def slots(img, ci, ri):
    """The 16 oscillator slots as a row of dim sockets. The lit dot of each slot (assets/slot_lit.png) is a separate component
    that tools/slot_lights.py puts over its socket while Voices reaches that slot."""
    d = ImageDraw.Draw(img); x, y = COLX[ci], ROWY[ri]
    for cx, cy in slot_centres(): d.ellipse([cx - 9, cy - 9, cx + 9, cy + 9], fill=mix(BG, CREAM, 0.10), outline=mix(BG, CREAM, 0.22))
    d.text((x + 12, y + 88), "16 OSCILLATOR SLOTS", font=MONO(10), fill=WMUTED, anchor="lm")

def slot_lit(out):
    s = 4; im = Image.new("RGBA", (18 * s, 18 * s), (0, 0, 0, 0)); ImageDraw.Draw(im).ellipse([0, 0, 18 * s - 1, 18 * s - 1], fill=GLOW + (255,) if len(GLOW) == 3 else GLOW)
    im.resize((18, 18), Image.LANCZOS).save(os.path.join(out, "slot_lit.png"))

def wave_legend(img, ci, ri):
    """Four tiny wave glyphs (sine, triangle, saw, pulse) in the name row of the Wave cell: the stops of the Wave knob."""
    d = ImageDraw.Draw(img); x, y = COLX[ci], ROWY[ri]; gw, gh, gap = 19, 13, 6
    x0 = x + CW - 6 - (4 * gw + 3 * gap); y0 = y + 12
    def poly(pts, i): d.line([(x0 + i * (gw + gap) + px, y0 + py) for px, py in pts], fill=WMUTED, width=2, joint="curve")
    poly([(t * gw / 24, gh / 2 - math.sin(2 * math.pi * t / 24) * gh / 2) for t in range(25)], 0)        # sine
    poly([(0, gh), (gw / 2, 0), (gw, gh)], 1)                                                              # triangle
    poly([(0, gh), (gw, 0), (gw, gh)], 2)                                                                  # saw
    poly([(0, gh), (0, 0), (gw / 2, 0), (gw / 2, gh), (gw, gh)], 3)                                        # pulse

def load_logo():
    """The rocket + name, white background removed. Returns None if the file or numpy is missing."""
    path = os.path.join(HERE, "..", "brand", "soap-box-rocket-logo-name.png")
    try:
        import numpy as np
        a = np.array(Image.open(path).convert("RGBA")).astype(float)
    except Exception:
        return None
    mn, mx = a[..., :3].min(-1), a[..., :3].max(-1)
    neutral = (mx - mn) < 24                                         # white paper and anti-aliased black ink
    a[..., 3] = np.where(neutral, np.clip((235 - mn) / (235 - 70), 0, 1) * 255, 255)
    a[..., :3] = np.where(neutral[..., None], 0, a[..., :3])        # neutral pixels become pure black ink
    logo = Image.fromarray(a.astype("uint8"), "RGBA"); return logo.crop(logo.getbbox())

def logo_plate(img, logo):
    """Logo and name stacked on a flat cream plate in column 4, with clear space above (header) and below (warning strip)."""
    PX0, PY_0, PX1, PY_1 = 977, 54, 1263, 592
    d = ImageDraw.Draw(img); d.rounded_rectangle([PX0, PY_0, PX1, PY_1], radius=10, fill=PLATE_CREAM)
    cx = (PX0 + PX1) // 2
    if logo is not None:
        l = logo.copy(); l.thumbnail((246, 270), Image.LANCZOS); img.alpha_composite(l, (cx - l.width // 2, 86 + (270 - l.height) // 2))
    else:
        d.text((cx, 221), "SOAP BOX\nROCKET", font=BOLD(36), fill=PLATE_INK, anchor="mm", align="center")
    stencil(img, (cx, 428), "NTP-16", BOLD(66), anchor="mm", fill=PLATE_INK, cut=PLATE_CREAM)
    d.text((cx, 494), "OSCILLATOR", font=BOLD(25), fill=ACCENT, anchor="mm")
    d.text((cx, 536), "16 SLOTS · SUB · FM", font=MONO(13), fill=(0x3a, 0x3d, 0x36), anchor="mm")

def page_flow(out):
    img = base(); columns(img, 4); slots(img, 2, 3); wave_legend(img, 0, 2)
    header(img, ["OSCILLATOR", "STACK", "DETUNE", "OUTPUT"]); bottom_rail(img); img.convert("RGB").save(os.path.join(out, "page_flow.png"))

def page_ctrl(out):
    img = base(); columns(img, 3); logo_plate(img, load_logo())
    header(img, ["PHASE SYNC", "AUXILIARY", "CONTROLLERS"], span=(3, "NTP-16")); bottom_rail(img); img.convert("RGB").save(os.path.join(out, "page_ctrl.png"))

# The Envelope widget (drawn by the MPC) sits inside this rectangle; keep in step with tools/add_envelope.py.
ENV_BOX = (689, 53, 566, 524)

def curve_legend(img, ci, ri):
    """Small legend in the free cell: what the curve knobs do."""
    d = ImageDraw.Draw(img); x, y = COLX[ci], ROWY[ri]
    def shp(p, c):
        k = 9.0 * abs(c)
        if k < 1e-3: return p
        return (1 - math.exp(-k * p)) / (1 - math.exp(-k)) if c > 0 else (math.exp(-k * (1 - p)) - math.exp(-k)) / (1 - math.exp(-k))
    for i, (c, lab) in enumerate(((-1.0, "-100"), (0.0, "0"), (1.0, "+100"))):
        bx, by, bw, bh = x + 22 + i * 88, y + 18, 60, 46
        d.line([(bx + t, by + bh - bh * shp(t / bw, c)) for t in range(bw + 1)], fill=ACCENT, width=3)
        d.text((bx + bw / 2, by + bh + 16), lab, font=MONO(10), fill=WMUTED, anchor="mm")

def page_env(out):
    img = base(); columns(img, 2, wide_tab=True); curve_legend(img, 1, 3)
    d = ImageDraw.Draw(img)                                           # the graph area; the MPC draws the live curve over it
    d.rounded_rectangle([663, 46, 1263, 598], radius=8, fill=DARKP)
    lay = Image.new("RGBA", (120, 22), (0, 0, 0, 0)); ImageDraw.Draw(lay).text((60, 11), "LEVEL", font=MONO(11), fill=WMUTED, anchor="mm")
    img.alpha_composite(lay.rotate(90, expand=True), (664, 249))
    d.text((1250, 588), "TIME →", font=MONO(11), fill=WMUTED, anchor="rm")
    header(img, ["ENVELOPE", "CURVES"], span=(2, "ENVELOPE GRAPH")); bottom_rail(img); img.convert("RGB").save(os.path.join(out, "page_env.png"))

def page_lfo(out):
    img = base(); columns(img, 4)
    header(img, ["LFO 1", "LFO 2", "LFO 3", "LFO 4"]); bottom_rail(img); img.convert("RGB").save(os.path.join(out, "page_lfo.png"))

def render(key, out):
    set_palette(key); os.makedirs(out, exist_ok=True); page_flow(out); slot_lit(out); page_ctrl(out); page_env(out); page_lfo(out)

def envelope_style(key):
    """Colours for the MPC's Envelope widget (tools/add_envelope.py), ARGB hex."""
    set_palette(key); h = lambda c, a="ff": a + "%02x%02x%02x" % tuple(c)
    if LIGHT:
        bg, scale, hi, line = DARKP, mix(DARKP, INK, 0.18), INK, INK
    else:
        bg, scale, hi, line = DARKP, mix(PLATE, CREAM, 0.14), CREAM, CREAM
    return {"background": h(bg), "scale": h(scale), "line": h(ACCENT), "fill": h(ACCENT, "50"), "highlight": h(hi),
            "handleLine": h(line), "handleFill": h(bg), "handleText": h(line), "pressedFill": h(ACCENT)}

def write_ui(key, path):
    u = json.load(open(path)); st = ui_style(key); u["kit"], u["style"] = st["kit"], st["style"]
    open(path, "w").write(json.dumps(u, indent=2) + "\n")
    open(os.path.join(os.path.dirname(path), "art", "envelope_style.json"), "w").write(json.dumps(envelope_style(key), indent=2) + "\n")

if __name__ == "__main__":
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--palette", default=DEFAULT_PALETTE, choices=sorted(PALETTES)); ap.add_argument("--out", default=os.path.join(HERE, "..", "assets"))
    ap.add_argument("--write-ui", action="store_true", help="also update ui.json (kit accent and style colours) to match")
    ap.add_argument("--list", action="store_true"); a = ap.parse_args()
    if a.list:
        for k, v in PALETTES.items(): print("%-11s %s" % (k, v[0]))
    else:
        render(a.palette, a.out); print("wrote page_flow.png, slot_lit.png, page_ctrl.png, page_env.png, page_lfo.png (palette: %s)" % a.palette)
        if a.write_ui: write_ui(a.palette, os.path.join(HERE, "..", "ui.json")); print("updated ui.json")
