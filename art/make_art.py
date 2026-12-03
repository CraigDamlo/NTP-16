#!/usr/bin/env python3
"""NTP-16 panel art: a control-room mimic diagram of a nuclear thermal rocket.

Each Q-Link COLUMN is one stage of the engine: tank -> turbopump -> reactor -> nozzle. The look is clean on purpose:
solid instrument windows, riveted column plates, coloured pipes with valves, and a few instrument graphics.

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

def over(img, layer): img.alpha_composite(layer)
def new_layer(): return Image.new("RGBA", (W, H), (0, 0, 0, 0))

def base():
    img = Image.new("RGBA", (W, H), BG + (255,))
    rnd = random.Random(7); px = img.load()
    for y in range(H):
        for x in range(W):
            r, g, b, a = px[x, y]; d = rnd.randint(-4, 4); px[x, y] = (max(0, r + d), max(0, g + d), max(0, b + d), 255)
    g = new_layer(); d = ImageDraw.Draw(g)           # faint blueprint grid
    for x in range(0, W, 32): d.line([(x, 0), (x, H)], fill=GRID)
    for y in range(0, H, 32): d.line([(0, y), (W, y)], fill=GRID)
    over(img, g); return img

def rivet(d, x, y, r=3):
    d.ellipse([x - r, y - r, x + r, y + r], fill=RIV, outline=DARK)
    d.ellipse([x - r + 1, y - r + 1, x, y], fill=RIVHI)

def stencil(img, xy, text, f, fill=None, anchor="la", cut=None):
    d = ImageDraw.Draw(img); d.text(xy, text, font=f, fill=fill or CREAM, anchor=anchor)
    bb = d.textbbox(xy, text, font=f, anchor=anchor); h = bb[3] - bb[1]
    for fr in (0.34, 0.68):
        y = int(bb[1] + h * fr); d.line([(bb[0] - 1, y), (bb[2] + 1, y)], fill=cut or BG, width=1)

def plate(img, ci):
    d = ImageDraw.Draw(img); x = PLX[ci]
    d.rounded_rectangle([x, PY0, x + PLW - 1, PY1], radius=12, fill=PLATE, outline=EDGE, width=2)
    for (rx, ry) in [(x + 7, PY0 + 7), (x + PLW - 8, PY0 + 7), (x + 7, PY1 - 7), (x + PLW - 8, PY1 - 7)]: rivet(d, rx, ry)
    if COLS: d.rectangle([x + 18, PY0 + 4, x + PLW - 19, PY0 + 8], fill=COLS[ci])        # swatch-coloured stage tab
    for gy in (174, 324, 475):                               # weld seams in the gaps between control rows
        d.line([(x + 6, gy - 3), (x + PLW - 7, gy - 3)], fill=DARK, width=1)
        d.line([(x + 6, gy + 3), (x + PLW - 7, gy + 3)], fill=SEAM, width=1)
        for rx in range(x + 18, x + PLW - 10, 26): rivet(d, rx, gy, 2)

def window(img, ci, ri):
    d = ImageDraw.Draw(img)
    d.rounded_rectangle([COLX[ci] - 4, ROWY[ri] - 3, COLX[ci] + CW + 3, ROWY[ri] + CH + 3], radius=6, fill=DARKP, outline=WEDGE, width=1)

def pipe(img, gi, color, y=PIPE_Y, valve=True):
    """Pipe through the 22px gap right of column gi, with flanges, a valve and a flow arrow."""
    d = ImageDraw.Draw(img); x0, x1 = PLX[gi] + PLW - 4, PLX[gi + 1] + 4
    d.rectangle([x0, y - 7, x1, y + 7], fill=mix(color, BG, 0.45), outline=DARK)
    d.line([(x0, y - 4), (x1, y - 4)], fill=color, width=2)
    for fx in (x0, x1 - 3): d.rectangle([fx, y - 12, fx + 3, y + 12], fill=mix(PLATE, CREAM, 0.3), outline=DARK)
    if valve:
        cx = (x0 + x1) // 2
        d.polygon([(cx - 9, y - 9), (cx, y), (cx - 9, y + 9)], fill=CREAM, outline=DARK)
        d.polygon([(cx + 9, y - 9), (cx, y), (cx + 9, y + 9)], fill=CREAM, outline=DARK)
        d.line([(cx, y), (cx, y - 20)], fill=CREAM, width=2); d.line([(cx - 6, y - 20), (cx + 6, y - 20)], fill=CREAM, width=3)
    d.polygon([(x0 + 3, y + 17), (x0 + 3, y + 25), (x0 + 11, y + 21)], fill=color)            # flow arrow

def sense_line(img, gi, y):
    d = ImageDraw.Draw(img); x0, x1 = PLX[gi] + PLW - 3, PLX[gi + 1] + 3
    for x in range(x0, x1, 6): d.line([(x, y), (x + 3, y)], fill=MUTED, width=2)

def header(img, titles):
    d = ImageDraw.Draw(img); d.rectangle([0, 0, W, 33], fill=HEADER); d.line([(0, 33), (W, 33)], fill=ACCENT, width=2)
    for i, (ru, en) in enumerate(titles):
        x = PLX[i] + 6
        tick = COLS[i] if COLS else ACCL
        d.rectangle([x, 11, x + 5, 23], fill=tick)
        d.text((x + 12, 17), "%02d" % (i + 1), font=MONO(12), fill=tick, anchor="lm")
        d.text((x + 38, 17), ru, font=BOLD(14), fill=CREAM, anchor="lm")
        d.text((PLX[i] + PLW - 8, 17), en, font=MONO(10), fill=HMUTED, anchor="rm")
    rivet(d, 5, 5); rivet(d, W - 5, 5)

def stripes(w, h, stripe=8):
    layer = Image.new("RGBA", (w, h), DARK + (255,)); ld = ImageDraw.Draw(layer)
    for i in range(-h, w + h, stripe * 2): ld.polygon([(i, h), (i + stripe, h), (i + stripe + h, 0), (i + h, 0)], fill=ACCENT + (255,))
    return layer

def bottom_rail(img):
    img.paste(stripes(W, 12), (0, 616)); ImageDraw.Draw(img).line([(0, 615), (W, 615)], fill=DARK)

def fuel_elements(img, ci, ri):
    """16 fuel elements = the 16 oscillator slots."""
    d = ImageDraw.Draw(img); x, y = COLX[ci], ROWY[ri]
    glow = new_layer(); gd = ImageDraw.Draw(glow)
    for r in range(2):
        for c in range(8):
            cx, cy = x + 23 + c * 33, y + 28 + r * 31; gd.ellipse([cx - 16, cy - 16, cx + 16, cy + 16], fill=GLOW + (60,))
    over(img, glow.filter(ImageFilter.GaussianBlur(5)))
    for r in range(2):
        for c in range(8):
            cx, cy = x + 23 + c * 33, y + 28 + r * 31
            d.ellipse([cx - 11, cy - 11, cx + 11, cy + 11], fill=GLOW, outline=mix(GLOW, (0, 0, 0), 0.6), width=2)
            d.ellipse([cx - 6, cy - 6, cx - 1, cy - 1], fill=mix(GLOW, (255, 255, 255), 0.6))
    d.text((x + 8, y + 92), "16 × FUEL ELEMENTS", font=MONO(12), fill=WTXT, anchor="lm")
    d.text((x + CW - 8, y + 92), "= 16 OSCILLATOR SLOTS", font=MONO(10), fill=WMUTED, anchor="rm")

def control_drums(img, ci, ri):
    d = ImageDraw.Draw(img); x, y = COLX[ci], ROWY[ri]; cx, cy = x + 56, y + 53
    d.ellipse([cx - 44, cy - 44, cx + 44, cy + 44], outline=WMUTED, width=2)
    d.ellipse([cx - 12, cy - 12, cx + 12, cy + 12], fill=GLOW, outline=mix(GLOW, (0, 0, 0), 0.6), width=2)
    for k in range(8):                                          # rotating drums, absorber on one half
        a = math.radians(k * 45); px, py = cx + 30 * math.cos(a), cy + 30 * math.sin(a)
        d.ellipse([px - 9, py - 9, px + 9, py + 9], fill=(CREAM if not LIGHT else (0xf4, 0xf2, 0xe6)), outline=DARK)
        d.pieslice([px - 9, py - 9, px + 9, py + 9], a * 180 / math.pi + 90, a * 180 / math.pi + 270, fill=DARK if LIGHT else mix(BG, PLATE, 0.5))
    d.text((x + 116, y + 38), "CONTROL DRUMS", font=BOLD(16), fill=WTXT, anchor="lm")
    d.text((x + 116, y + 62), "PHASE SYNC", font=MONO(11), fill=WMUTED, anchor="lm")
    d.text((x + 116, y + 78), "SYNC = DRUM TURN", font=MONO(10), fill=WMUTED, anchor="lm")

def gauge(img, ci, ri, label_ru, label_en, frac):
    d = ImageDraw.Draw(img); x, y = COLX[ci], ROWY[ri]; cx, cy, r = x + 56, y + 53, 42
    d.ellipse([cx - r, cy - r, cx + r, cy + r], fill=((0xf4, 0xf2, 0xe6) if LIGHT else mix(BG, (0, 0, 0), 0.25)), outline=(DARK if LIGHT else mix(PLATE, CREAM, 0.45)), width=3)
    for k in range(0, 11):
        a = math.radians(135 + 27 * k)
        d.line([(cx + (r - 9) * math.cos(a), cy + (r - 9) * math.sin(a)), (cx + (r - 3) * math.cos(a), cy + (r - 3) * math.sin(a))], fill=WTXT if k < 8 else ACCENT, width=2)
    a = math.radians(135 + 270 * frac); d.line([(cx, cy), (cx + (r - 8) * math.cos(a), cy + (r - 8) * math.sin(a))], fill=ACCENT, width=3)
    d.ellipse([cx - 4, cy - 4, cx + 4, cy + 4], fill=WTXT)
    d.text((x + 116, y + 44), label_ru, font=BOLD(18), fill=WTXT, anchor="lm"); d.text((x + 116, y + 68), label_en, font=MONO(11), fill=WMUTED, anchor="lm")

def bargraph(img, ci, ri, label_ru, label_en, lit):
    d = ImageDraw.Draw(img); x, y = COLX[ci], ROWY[ri]
    for k in range(20):
        if LIGHT: col = MUTED if k < 12 else (GLOW if k < 16 else ACCENT)
        else: col = mix(CREAM, BG, 0.35) if k < 12 else (mix(ACCENT, CREAM, 0.3) if k < 16 else ACCENT)
        bx = x + 12 + k * 12
        d.rectangle([bx, y + 22, bx + 8, y + 60], fill=col if k < lit else (mix(DARKP, INK, 0.12) if LIGHT else mix(BG, PLATE, 0.6)), outline=DARK)
    d.text((x + 12, y + 80), label_ru, font=BOLD(16), fill=WTXT, anchor="lm"); d.text((x + CW - 8, y + 80), label_en, font=MONO(11), fill=WMUTED, anchor="rm")

def nameplate(img, ci):
    d = ImageDraw.Draw(img); x0, x1 = PLX[ci] + 14, PLX[ci] + PLW - 14; y0, y1 = 60, 590
    d.rounded_rectangle([x0, y0, x1, y1], radius=8, fill=NPF, outline=mix(NPF, CREAM, 0.42), width=3)
    for rx, ry in [(x0 + 12, y0 + 12), (x1 - 12, y0 + 12), (x0 + 12, y1 - 12), (x1 - 12, y1 - 12)]: rivet(d, rx, ry, 5)
    cx = (x0 + x1) // 2
    d.text((cx, y0 + 40), "CAUTION", font=BOLD(26), fill=ACCL, anchor="mm")
    img.paste(stripes(x1 - x0 - 40, 14), (x0 + 20, y0 + 64))
    stencil(img, (cx, 250), "NTP", BOLD(92), anchor="mm", cut=NPF); stencil(img, (cx, 345), "16", BOLD(92), anchor="mm", cut=NPF)
    d.text((cx, 410), "OSCILLATOR", font=BOLD(24), fill=ACCL, anchor="mm")
    d.line([(x0 + 24, 440), (x1 - 24, 440)], fill=HMUTED, width=1)
    for i, t in enumerate(["NUCLEAR THERMAL", "PROPULSION OSCILLATOR", "16 SLOTS · PHASE SYNC"]):
        d.text((cx, 462 + i * 18), t, font=MONO(11), fill=CREAM, anchor="mm")
    d.text((cx, 540), "SOAP BOX ROCKET", font=BOLD(15), fill=CREAM, anchor="mm")
    d.text((cx, 560), "MODEL NTP-16 · SERIAL 0016", font=MONO(10), fill=HMUTED, anchor="mm")

def wave_legend(img, ci, ri):
    """Four tiny wave glyphs (sine, triangle, saw, pulse) in the name row of the Wave cell: the stops of the Wave knob."""
    d = ImageDraw.Draw(img); x, y = COLX[ci], ROWY[ri]; gw, gh, gap = 19, 13, 6
    x0 = x + CW - 6 - (4 * gw + 3 * gap); y0 = y + 12
    def poly(pts, i): d.line([(x0 + i * (gw + gap) + px, y0 + py) for px, py in pts], fill=WMUTED, width=2, joint="curve")
    poly([(t * gw / 24, gh / 2 - math.sin(2 * math.pi * t / 24) * gh / 2) for t in range(25)], 0)        # sine
    poly([(0, gh), (gw / 2, 0), (gw, gh)], 1)                                                              # triangle
    poly([(0, gh), (gw, 0), (gw, gh)], 2)                                                                  # saw
    poly([(0, gh), (0, 0), (gw / 2, 0), (gw / 2, gh), (gw, gh)], 3)                                        # pulse

def page_flow(out):
    img = base()
    for i in range(4): plate(img, i)
    for ci in range(4):
        for ri in range(4): window(img, ci, ri)
    fuel_elements(img, 2, 3); wave_legend(img, 0, 2)
    pipe(img, 0, COLD); pipe(img, 1, COLD); pipe(img, 2, HOT)
    for gi in range(3): sense_line(img, gi, 174); sense_line(img, gi, 475)
    header(img, [("TANK", "SOURCE · PITCH / WAVE"), ("TURBOPUMP", "STACK"), ("REACTOR", "DETUNE · DRIFT"), ("NOZZLE", "THRUST · OUTPUT")])
    bottom_rail(img); img.convert("RGB").save(os.path.join(out, "page_flow.png"))

# ---- brand logo (optional; see brand/README.md) --------------------------------------------------------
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

def span_header(img, x0, x1, num, ru, en, tick):
    d = ImageDraw.Draw(img); d.rectangle([x0, 0, x1, 32], fill=HEADER)
    d.rectangle([x0 + 6, 11, x0 + 11, 23], fill=tick); d.text((x0 + 18, 17), num, font=MONO(12), fill=tick, anchor="lm")
    d.text((x0 + 44, 17), ru, font=BOLD(14), fill=CREAM, anchor="lm"); d.text((x1 - 10, 17), en, font=MONO(10), fill=HMUTED, anchor="rm")

def wide_plate(img):
    """One plate across columns 3 and 4."""
    d = ImageDraw.Draw(img); d.rounded_rectangle([653, PY0, 1270, PY1], radius=12, fill=PLATE, outline=EDGE, width=2)
    for (rx, ry) in [(660, PY0 + 7), (1263, PY0 + 7), (660, PY1 - 7), (1263, PY1 - 7)]: rivet(d, rx, ry)

def logo_nameplate(img, logo):
    d = ImageDraw.Draw(img); x0, y0, x1, y1 = 675, 62, 1250, 588
    d.rounded_rectangle([x0, y0, x1, y1], radius=8, fill=NPF, outline=mix(NPF, CREAM, 0.42), width=3)
    for rx, ry in [(x0 + 14, y0 + 14), (x1 - 14, y0 + 14), (x0 + 14, y1 - 14), (x1 - 14, y1 - 14)]: rivet(d, rx, ry, 5)
    cx = (x0 + x1) // 2
    d.text((cx, y0 + 40), "CAUTION", font=BOLD(26), fill=ACCL, anchor="mm"); img.paste(stripes(x1 - x0 - 80, 12), (x0 + 40, y0 + 62))
    bx, by, bs = x0 + 34, y0 + 100, 280                              # cream enamel badge for the logo
    d.rounded_rectangle([bx, by, bx + bs, by + bs], radius=14, fill=(0xec, 0xe3, 0xc6), outline=mix(NPF, CREAM, 0.55), width=4)
    for rx, ry in [(bx + 14, by + 14), (bx + bs - 14, by + 14), (bx + 14, by + bs - 14), (bx + bs - 14, by + bs - 14)]: rivet(d, rx, ry, 4)
    if logo is not None:
        l = logo.copy(); l.thumbnail((bs - 44, bs - 44), Image.LANCZOS); img.alpha_composite(l, (bx + (bs - l.width) // 2, by + (bs - l.height) // 2))
    else:
        d.text((bx + bs // 2, by + bs // 2), "SOAP BOX\nROCKET", font=BOLD(30), fill=(0x23, 0x27, 0x28), anchor="mm", align="center")
    rx0 = bx + bs + 24; rcx = rx0 + (x1 - 34 - rx0) // 2
    stencil(img, (rcx, y0 + 190), "NTP", BOLD(78), anchor="mm", cut=NPF); stencil(img, (rcx, y0 + 285), "16", BOLD(78), anchor="mm", cut=NPF)
    d.text((rcx, y0 + 350), "OSCILLATOR", font=BOLD(20), fill=ACCL, anchor="mm")
    d.line([(x0 + 40, y0 + 404), (x1 - 40, y0 + 404)], fill=HMUTED, width=1)
    for i, tx in enumerate(["NUCLEAR THERMAL PROPULSION OSCILLATOR", "16 SLOTS · PHASE SYNC · FM · SHAPED ENVELOPE"]):
        d.text((cx, y0 + 432 + i * 24), tx, font=MONO(13), fill=CREAM, anchor="mm")
    d.text((cx, y1 - 44), "SOAP BOX ROCKET™ AND LOGO © 2026 SOAP BOX ROCKET", font=MONO(10), fill=HMUTED, anchor="mm")
    d.text((cx, y1 - 26), "MODEL NTP-16 · SERIAL 0016", font=MONO(10), fill=HMUTED, anchor="mm")

def page_ctrl(out):
    img = base(); plate(img, 0); plate(img, 1); wide_plate(img)
    for ci in (0, 1):
        for ri in range(4): window(img, ci, ri)
    control_drums(img, 0, 3); gauge(img, 1, 2, "PRESSURE", "COOLANT LOOP", 0.55); bargraph(img, 1, 3, "TEMP", "COOLANT LOOP", 13)
    logo_nameplate(img, load_logo())
    pipe(img, 0, HOT); pipe(img, 1, HOT)
    for gi in range(2): sense_line(img, gi, 174); sense_line(img, gi, 475)
    header(img, [("CONTROL DRUMS", "PHASE SYNC"), ("COOLANT LOOP", "FM"), ("", ""), ("", "")])
    span_header(img, 653, 1270, "03", "NTP-16", "SOAP BOX ROCKET", COLS[2] if COLS else ACCL)
    bottom_rail(img); img.convert("RGB").save(os.path.join(out, "page_ctrl.png"))

# The Envelope widget (drawn by the MPC) sits inside this rectangle; keep in step with tools/add_envelope.py.
ENV_BOX = (689, 53, 566, 524)

def curve_legend(img, ci, ri):
    """Static legend in the free cell: what the curve knobs do."""
    d = ImageDraw.Draw(img); x, y = COLX[ci], ROWY[ri]
    def shp(p, c):
        k = 9.0 * abs(c)
        if k < 1e-3: return p
        return (1 - math.exp(-k * p)) / (1 - math.exp(-k)) if c > 0 else (math.exp(-k * (1 - p)) - math.exp(-k)) / (1 - math.exp(-k))
    for i, (c, lab) in enumerate(((-1.0, "-100%"), (0.0, "0% LINEAR"), (1.0, "+100% EXP"))):
        bx, by, bw, bh = x + 14 + i * 90, y + 16, 66, 50
        d.line([(bx, by + bh), (bx + bw, by + bh)], fill=WMUTED, width=1); d.line([(bx, by), (bx, by + bh)], fill=WMUTED, width=1)
        d.line([(bx + t, by + bh - bh * shp(t / bw, c)) for t in range(bw + 1)], fill=ACCENT, width=3)
        d.text((bx + bw / 2, by + bh + 16), lab, font=MONO(9), fill=WTXT, anchor="mm")
    d.text((x + CW / 2, y + 96), "CURVE SHAPE PER STAGE", font=MONO(9), fill=WMUTED, anchor="mm")

def page_env(out):
    img = base(); plate(img, 0); plate(img, 1); wide_plate(img)
    for ri in range(4): window(img, 0, ri)
    for ri in range(4): window(img, 1, ri)
    curve_legend(img, 1, 3)
    d = ImageDraw.Draw(img)                                           # the graph window; the MPC draws the live curve over it
    d.rounded_rectangle([663, 45, 1263, 605], radius=6, fill=DARKP, outline=WEDGE, width=1)
    lay = Image.new("RGBA", (120, 22), (0, 0, 0, 0)); ImageDraw.Draw(lay).text((60, 11), "LEVEL", font=MONO(11), fill=WMUTED, anchor="mm")
    img.alpha_composite(lay.rotate(90, expand=True), (664, 249))
    d.text((1250, 592), "TIME →", font=MONO(11), fill=WMUTED, anchor="rm")
    pipe(img, 0, HOT); pipe(img, 1, HOT)
    for gi in range(2): sense_line(img, gi, 174); sense_line(img, gi, 475)
    header(img, [("ENVELOPE", "TIMES · SUSTAIN"), ("CURVES", "SHAPE PER STAGE"), ("", ""), ("", "")])
    span_header(img, 653, 1270, "03", "ENVELOPE GRAPH", "DRAG THE HANDLES · DRAG THE DIAMONDS TO BEND A CURVE", COLS[2] if COLS else ACCL)
    bottom_rail(img); img.convert("RGB").save(os.path.join(out, "page_env.png"))

def render(key, out):
    set_palette(key); os.makedirs(out, exist_ok=True); page_flow(out); page_ctrl(out); page_env(out)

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
        render(a.palette, a.out); print("wrote page_flow.png, page_ctrl.png, page_env.png (palette: %s)" % a.palette)
        if a.write_ui: write_ui(a.palette, os.path.join(HERE, "..", "ui.json")); print("updated ui.json")
