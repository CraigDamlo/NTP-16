#!/usr/bin/env python3
"""NTP-16 panel art v2: a Soviet-style control-room mimic diagram (мнемосхема) of a nuclear thermal rocket.

Each Q-Link COLUMN is one stage of the engine: tank -> turbopump -> reactor -> nozzle.
Writes ../assets/page_flow.png and page_ctrl.png. Needs Pillow.

Geometry (generator's column layout, 1280x628 touch area):
  control cells 278x107 at x = 23/343/663/983, y = 45/196/346/497
  column plates x = 13/333/653/973 (w 298), y 35..614; 22 px gaps between plates carry the pipes
"""
import math, os, random
from PIL import Image, ImageDraw, ImageFont, ImageFilter

W, H = 1280, 628
BG, PLATE, DARKP = (0x1f, 0x22, 0x1b), (0x27, 0x2a, 0x22), (0x14, 0x16, 0x11)
CREAM, MUTED, RED, DARK = (0xe9, 0xdc, 0xb0), (0x7b, 0x78, 0x60), (0xe0, 0x55, 0x2a), (0x10, 0x12, 0x0e)
COLD, HOT = (0x6f, 0x9f, 0xad), (0xe0, 0x55, 0x2a)
COLX, PLX, PLW = [23, 343, 663, 983], [13, 333, 653, 973], 298
ROWY, CW, CH = [45, 196, 346, 497], 278, 107
PY0, PY1, PIPE_Y = 35, 614, 324
FD = "/usr/share/fonts/truetype/dejavu/"
BOLD = lambda s: ImageFont.truetype(FD + "DejaVuSansCondensed-Bold.ttf", s)
MONO = lambda s: ImageFont.truetype(FD + "DejaVuSansMono-Bold.ttf", s)
OUT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "assets")

def over(img, layer): img.alpha_composite(layer)
def new_layer(): return Image.new("RGBA", (W, H), (0, 0, 0, 0))

def base():
    img = Image.new("RGBA", (W, H), BG + (255,))
    rnd = random.Random(7); px = img.load()
    for y in range(H):
        for x in range(W):
            r, g, b, a = px[x, y]; d = rnd.randint(-4, 4); px[x, y] = (r + d, g + d, b + d, 255)
    g = new_layer(); d = ImageDraw.Draw(g)           # faint blueprint grid
    for x in range(0, W, 32): d.line([(x, 0), (x, H)], fill=(255, 255, 255, 9))
    for y in range(0, H, 32): d.line([(0, y), (W, y)], fill=(255, 255, 255, 9))
    over(img, g); return img

def rivet(d, x, y, r=3):
    d.ellipse([x - r, y - r, x + r, y + r], fill=(0x3a, 0x3d, 0x32), outline=DARK)
    d.ellipse([x - r + 1, y - r + 1, x, y], fill=(0x6a, 0x6c, 0x5a))

def stencil(img, xy, text, f, fill=CREAM, anchor="la"):
    d = ImageDraw.Draw(img); d.text(xy, text, font=f, fill=fill, anchor=anchor)
    bb = d.textbbox(xy, text, font=f, anchor=anchor); h = bb[3] - bb[1]
    for fr in (0.34, 0.68):
        y = int(bb[1] + h * fr); d.line([(bb[0] - 1, y), (bb[2] + 1, y)], fill=BG, width=1)

def plate(img, ci, tint=None):
    d = ImageDraw.Draw(img); x = PLX[ci]
    d.rounded_rectangle([x, PY0, x + PLW - 1, PY1], radius=12, fill=tint or PLATE, outline=(0x4a, 0x4d, 0x3e), width=2)
    for (rx, ry) in [(x + 7, PY0 + 7), (x + PLW - 8, PY0 + 7), (x + 7, PY1 - 7), (x + PLW - 8, PY1 - 7)]: rivet(d, rx, ry)
    for gy in (174, 324, 475):                               # weld seams in the gaps between control rows
        d.line([(x + 6, gy - 3), (x + PLW - 7, gy - 3)], fill=DARK, width=1)
        d.line([(x + 6, gy + 3), (x + PLW - 7, gy + 3)], fill=(0x3c, 0x3f, 0x33), width=1)
        for rx in range(x + 18, x + PLW - 10, 26): rivet(d, rx, gy, 2)

def window(img, ci, ri, alpha=255):
    g = new_layer(); d = ImageDraw.Draw(g)
    d.rounded_rectangle([COLX[ci] - 4, ROWY[ri] - 3, COLX[ci] + CW + 3, ROWY[ri] + CH + 3], radius=6, fill=DARKP + (alpha,), outline=(0x5a, 0x5d, 0x4a, 255), width=1)
    over(img, g)

def pipe(img, gi, color, y=PIPE_Y, valve=True):
    """Pipe through the 22px gap right of column gi, with flanges, a valve and a flow arrow."""
    d = ImageDraw.Draw(img); x0, x1 = PLX[gi] + PLW - 4, PLX[gi + 1] + 4
    d.rectangle([x0, y - 7, x1, y + 7], fill=tuple(int(c * 0.55) for c in color), outline=DARK)
    d.line([(x0, y - 4), (x1, y - 4)], fill=color, width=2)
    for fx in (x0, x1 - 3): d.rectangle([fx, y - 12, fx + 3, y + 12], fill=(0x55, 0x58, 0x48), outline=DARK)
    if valve:
        cx = (x0 + x1) // 2
        d.polygon([(cx - 9, y - 9), (cx, y), (cx - 9, y + 9)], fill=CREAM, outline=DARK)
        d.polygon([(cx + 9, y - 9), (cx, y), (cx + 9, y + 9)], fill=CREAM, outline=DARK)
        d.line([(cx, y), (cx, y - 20)], fill=CREAM, width=2); d.line([(cx - 6, y - 20), (cx + 6, y - 20)], fill=CREAM, width=3)
    d.polygon([(x0 + 3, y + 17), (x0 + 3, y + 25), (x0 + 11, y + 21)], fill=color)            # flow arrow

def sense_line(img, gi, y, color=MUTED):
    d = ImageDraw.Draw(img); x0, x1 = PLX[gi] + PLW - 3, PLX[gi + 1] + 3
    for x in range(x0, x1, 6): d.line([(x, y), (x + 3, y)], fill=color, width=2)

def header(img, titles):
    d = ImageDraw.Draw(img); d.rectangle([0, 0, W, 33], fill=(0x2a, 0x2d, 0x24)); d.line([(0, 33), (W, 33)], fill=RED, width=2)
    for i, (ru, en) in enumerate(titles):
        x = PLX[i] + 6
        d.rectangle([x, 11, x + 5, 23], fill=RED)
        d.text((x + 12, 17), "%02d" % (i + 1), font=MONO(12), fill=RED, anchor="lm")
        d.text((x + 38, 17), ru, font=BOLD(14), fill=CREAM, anchor="lm")
        d.text((PLX[i] + PLW - 8, 17), en, font=MONO(10), fill=MUTED, anchor="rm")
    rivet(d, 5, 5); rivet(d, W - 5, 5)

def bottom_rail(img):
    layer = Image.new("RGBA", (W, 12), DARK + (255,)); ld = ImageDraw.Draw(layer)
    for i in range(-12, W + 12, 16): ld.polygon([(i, 12), (i + 8, 12), (i + 20, 0), (i + 12, 0)], fill=RED + (255,))
    img.paste(layer, (0, 616)); ImageDraw.Draw(img).line([(0, 615), (W, 615)], fill=DARK)

# ---- stage artwork ---------------------------------------------------------------------------------
def tank_art(img):
    g = new_layer(); d = ImageDraw.Draw(g); rnd = random.Random(3); x = PLX[0]
    d.rounded_rectangle([x + 16, 50, x + PLW - 17, 600], radius=80, outline=COLD + (105,), width=3)       # LH2 tank, domed ends
    d.rounded_rectangle([x + 17, 250, x + PLW - 18, 599], radius=78, fill=COLD + (16,))                    # liquid level
    d.line([(x + 17, 250), (x + PLW - 18, 250)], fill=COLD + (80,), width=2)
    for yy in (135, 565):                                                                                   # dome weld rings
        d.line([(x + 26, yy), (x + PLW - 27, yy)], fill=COLD + (50,), width=2)
    for _ in range(380):                                                                                    # frost
        px, py = rnd.randint(x + 10, x + PLW - 11), rnd.randint(PY0 + 8, PY1 - 8)
        d.ellipse([px, py, px + rnd.randint(1, 2), py + rnd.randint(1, 2)], fill=COLD + (rnd.randint(30, 80),))
    d.text((x + PLW // 2, 325), "LH2", font=BOLD(26), fill=COLD + (190,), anchor="mm")
    over(img, g)

def pump_art(img):
    g = new_layer(); d = ImageDraw.Draw(g); cx, cy = PLX[1] + PLW // 2, PIPE_Y
    d.ellipse([cx - 140, cy - 140, cx + 140, cy + 140], outline=MUTED + (100,), width=3)                   # casing
    for i in range(12):                                                                                     # curved impeller blades
        pts = []
        for k in range(16):
            r = 28 + k * 7.4; th = math.radians(i * 30) + k * 0.075
            pts.append((cx + r * math.cos(th), cy + r * math.sin(th)))
        d.line(pts, fill=COLD + (52,), width=3)
    d.ellipse([cx - 26, cy - 26, cx + 26, cy + 26], fill=(0x3a, 0x3d, 0x32, 150), outline=CREAM + (90,), width=2)
    for k in range(8):                                                                                      # bolt circle
        a = math.radians(k * 45 + 22); d.ellipse([cx + 152 * math.cos(a) - 4, cy + 152 * math.sin(a) - 4, cx + 152 * math.cos(a) + 4, cy + 152 * math.sin(a) + 4], fill=MUTED + (110,))
    over(img, g)

def reactor_art(img, fuel_cell=None):
    g = new_layer(); d = ImageDraw.Draw(g); x0 = PLX[2]
    d.rounded_rectangle([x0 + 14, 50, x0 + PLW - 15, 600], radius=30, outline=HOT + (105,), width=3)       # pressure vessel
    for xx in range(x0 + 34, x0 + PLW - 24, 17):                                                           # fuel element rods
        d.line([(xx, 92), (xx, 558)], fill=HOT + (30,), width=3)
        d.ellipse([xx - 4, 84, xx + 4, 92], fill=HOT + (60,)); d.ellipse([xx - 4, 558, xx + 4, 566], fill=HOT + (60,))
    for yy in (76, 580):                                                                                    # core plates
        d.line([(x0 + 22, yy), (x0 + PLW - 23, yy)], fill=HOT + (80,), width=2)
    over(img, g)
def fuel_elements(img, ci, ri):
    """16 fuel elements (ТВЭЛ) = the 16 oscillator slots."""
    d = ImageDraw.Draw(img); x, y = COLX[ci], ROWY[ri]
    glow = new_layer(); gd = ImageDraw.Draw(glow)
    for r in range(2):
        for c in range(8):
            cx, cy = x + 23 + c * 33, y + 28 + r * 31
            gd.ellipse([cx - 16, cy - 16, cx + 16, cy + 16], fill=HOT + (60,))
    over(img, glow.filter(ImageFilter.GaussianBlur(5)))
    for r in range(2):
        for c in range(8):
            cx, cy = x + 23 + c * 33, y + 28 + r * 31
            d.ellipse([cx - 11, cy - 11, cx + 11, cy + 11], fill=(0xf0, 0x8a, 0x3c), outline=(0x7a, 0x2c, 0x12), width=2)
            d.ellipse([cx - 6, cy - 6, cx - 1, cy - 1], fill=(0xff, 0xd8, 0x9a))
    d.text((x + 8, y + 92), "16 × ТВЭЛ", font=MONO(12), fill=CREAM, anchor="lm")
    d.text((x + CW - 8, y + 92), "FUEL ELEMENTS = SLOTS", font=MONO(10), fill=MUTED, anchor="rm")

def nozzle_art(img):
    x0 = PLX[3]; g = new_layer(); gd = ImageDraw.Draw(g)
    for x in range(x0, x0 + PLW):                               # hot exhaust plume, brighter towards the exit
        a = int(6 + 36 * ((x - x0) / PLW) ** 1.3); gd.line([(x, PY0 + 3), (x, PY1 - 3)], fill=HOT + (a,))
    mask = Image.new("L", (W, H), 0); ImageDraw.Draw(mask).rounded_rectangle([x0, PY0, x0 + PLW - 1, PY1], radius=12, fill=255)
    g.putalpha(Image.composite(g.getchannel("A"), Image.new("L", (W, H), 0), mask)); over(img, g)
    d = ImageDraw.Draw(img); top, bot = [], []
    for k in range(0, 41):                                      # bell contour: throat at the pipe, diverging to the right
        t = k / 40; x = x0 + 2 + t * (PLW - 6); h = 24 + 250 * t ** 1.7
        top.append((x, PIPE_Y - h)); bot.append((x, PIPE_Y + h))
    lay = new_layer(); ld = ImageDraw.Draw(lay)
    for pts in (top, bot): ld.line(pts, fill=CREAM + (85,), width=2)
    over(img, lay)

def control_drums(img, ci, ri):
    d = ImageDraw.Draw(img); x, y = COLX[ci], ROWY[ri]; cx, cy = x + 56, y + 53
    d.ellipse([cx - 44, cy - 44, cx + 44, cy + 44], outline=MUTED, width=2)
    d.ellipse([cx - 12, cy - 12, cx + 12, cy + 12], fill=(0xf0, 0x8a, 0x3c), outline=(0x7a, 0x2c, 0x12), width=2)
    for k in range(8):                                          # rotating drums, absorber on one half
        a = math.radians(k * 45); px, py = cx + 30 * math.cos(a), cy + 30 * math.sin(a)
        d.ellipse([px - 9, py - 9, px + 9, py + 9], fill=CREAM, outline=DARK)
        d.pieslice([px - 9, py - 9, px + 9, py + 9], a * 180 / math.pi + 90, a * 180 / math.pi + 270, fill=(0x30, 0x32, 0x28))
    d.text((x + 116, y + 36), "БАРАБАНЫ", font=BOLD(18), fill=CREAM, anchor="lm")
    d.text((x + 116, y + 60), "CONTROL DRUMS", font=MONO(11), fill=MUTED, anchor="lm")
    d.text((x + 116, y + 78), "SYNC = DRUM TURN", font=MONO(10), fill=MUTED, anchor="lm")

def gauge(img, ci, ri, label_ru, label_en, frac):
    d = ImageDraw.Draw(img); x, y = COLX[ci], ROWY[ri]; cx, cy, r = x + 56, y + 53, 42
    d.ellipse([cx - r, cy - r, cx + r, cy + r], fill=(0x1a, 0x1c, 0x16), outline=(0x6a, 0x6c, 0x5a), width=3)
    for k in range(0, 11):
        a = math.radians(135 + 27 * k); d.line([(cx + (r - 9) * math.cos(a), cy + (r - 9) * math.sin(a)), (cx + (r - 3) * math.cos(a), cy + (r - 3) * math.sin(a))], fill=CREAM if k < 8 else RED, width=2)
    a = math.radians(135 + 270 * frac); d.line([(cx, cy), (cx + (r - 8) * math.cos(a), cy + (r - 8) * math.sin(a))], fill=RED, width=3)
    d.ellipse([cx - 4, cy - 4, cx + 4, cy + 4], fill=CREAM)
    d.text((x + 116, y + 44), label_ru, font=BOLD(18), fill=CREAM, anchor="lm"); d.text((x + 116, y + 68), label_en, font=MONO(11), fill=MUTED, anchor="lm")

def bargraph(img, ci, ri, label_ru, label_en, lit):
    d = ImageDraw.Draw(img); x, y = COLX[ci], ROWY[ri]
    for k in range(20):
        col = (0x7a, 0x9a, 0x4a) if k < 12 else ((0xe0, 0xa0, 0x2a) if k < 16 else RED)
        on = k < lit; bx = x + 12 + k * 12
        d.rectangle([bx, y + 22, bx + 8, y + 60], fill=col if on else (0x26, 0x28, 0x20), outline=DARK)
    d.text((x + 12, y + 80), label_ru, font=BOLD(16), fill=CREAM, anchor="lm"); d.text((x + CW - 8, y + 80), label_en, font=MONO(11), fill=MUTED, anchor="rm")

def nameplate(img, ci):
    d = ImageDraw.Draw(img); x0, x1 = PLX[ci] + 14, PLX[ci] + PLW - 14; y0, y1 = 60, 590
    d.rounded_rectangle([x0, y0, x1, y1], radius=8, fill=(0x2c, 0x2f, 0x26), outline=(0x6a, 0x6c, 0x5a), width=3)
    for rx, ry in [(x0 + 12, y0 + 12), (x1 - 12, y0 + 12), (x0 + 12, y1 - 12), (x1 - 12, y1 - 12)]: rivet(d, rx, ry, 5)
    cx = (x0 + x1) // 2
    d.text((cx, y0 + 40), "ВНИМАНИЕ", font=BOLD(26), fill=RED, anchor="mm")
    layer = Image.new("RGBA", (x1 - x0 - 40, 14), DARK + (255,)); ld = ImageDraw.Draw(layer)
    for i in range(-14, layer.width + 14, 16): ld.polygon([(i, 14), (i + 8, 14), (i + 20, 0), (i + 12, 0)], fill=RED + (255,))
    img.paste(layer, (x0 + 20, y0 + 64))
    stencil(img, (cx, 250), "NTP", BOLD(92), anchor="mm"); stencil(img, (cx, 345), "16", BOLD(92), anchor="mm")
    d.text((cx, 410), "ЯРД-16", font=BOLD(26), fill=RED, anchor="mm")
    d.line([(x0 + 24, 440), (x1 - 24, 440)], fill=MUTED, width=1)
    for i, t in enumerate(["NUCLEAR THERMAL", "PROPULSION OSCILLATOR", "16 SLOTS · PHASE SYNC"]):
        d.text((cx, 462 + i * 18), t, font=MONO(11), fill=CREAM, anchor="mm")
    d.text((cx, 540), "SOAP BOX ROCKET", font=BOLD(15), fill=CREAM, anchor="mm")
    d.text((cx, 560), "ТУ 16-86 · № 0016", font=MONO(10), fill=MUTED, anchor="mm")

# ---- pages -----------------------------------------------------------------------------------------
def page_flow():
    img = base(); empties = {(2, 3)}
    for i in range(4): plate(img, i)
    for ci in range(4):
        for ri in range(4): window(img, ci, ri, alpha=222)
    tank_art(img); pump_art(img); reactor_art(img); nozzle_art(img)
    window(img, 2, 3, alpha=235)
    fuel_elements(img, 2, 3)
    pipe(img, 0, COLD); pipe(img, 1, COLD); pipe(img, 2, HOT)
    for gi in range(3): sense_line(img, gi, 174); sense_line(img, gi, 475)
    header(img, [("БАК", "SOURCE · PITCH / WAVE"), ("ТУРБОНАСОС", "STACK"), ("РЕАКТОР", "DETUNE · DRIFT"), ("СОПЛО", "THRUST · OUTPUT")])
    bottom_rail(img); img.convert("RGB").save(os.path.join(OUT, "page_flow.png")); print("wrote page_flow.png")

def page_ctrl():
    img = base()
    for i in range(4): plate(img, i)
    for ci, ris in ((0, range(3)), (1, range(2)), (2, range(4))):
        for ri in ris: window(img, ci, ri)
    for ci, ri in ((0, 3), (1, 2), (1, 3)): window(img, ci, ri)
    control_drums(img, 0, 3); gauge(img, 1, 2, "ДАВЛЕНИЕ", "PRESSURE", 0.55); bargraph(img, 1, 3, "ТЕМП.", "TEMP", 13)
    nameplate(img, 3)
    pipe(img, 0, HOT); pipe(img, 1, HOT); pipe(img, 2, HOT, valve=False)
    for gi in range(3): sense_line(img, gi, 174); sense_line(img, gi, 475)
    header(img, [("БАРАБАНЫ", "PHASE SYNC"), ("КОНТУР", "FM LOOP"), ("ПУСК", "START ENVELOPE"), ("ЯРД-16", "NTP-16")])
    bottom_rail(img); img.convert("RGB").save(os.path.join(OUT, "page_ctrl.png")); print("wrote page_ctrl.png")

if __name__ == "__main__":
    page_flow(); page_ctrl()
