#!/usr/bin/env python3
"""Draws the Sounds-browser tile: the 270 x 110 picture the MPC shows for NTP-16 under Sounds > INSTRUMENTS.

    python3 art/make_tile.py          # writes tile/soundsmode.png and docs/images/sounds-tile.png

build.sh copies tile/soundsmode.png to "Plugin Skins/browser_images/soundsmode.png" in the built plugin folder.
Needs Pillow. Uses brand/soap-box-rocket-logo-name-2048px.png (falls back to text if it is missing).
"""
import os, sys
HERE = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, HERE)
import make_art as M
from PIL import Image, ImageDraw, ImageFont

K = 4                                                    # draw at 4x and shrink: smooth edges at 270 x 110
W, H = 270 * K, 110 * K
FD = "/usr/share/fonts/truetype/dejavu/"
B = lambda s: ImageFont.truetype(FD + "DejaVuSansCondensed-Bold.ttf", int(s * K))
MO = lambda s: ImageFont.truetype(FD + "DejaVuSansMono-Bold.ttf", int(s * K))
PLATE_CREAM, INK = (0xec, 0xe3, 0xc6), (0x23, 0x27, 0x28)

def draw():
    M.set_palette(M.DEFAULT_PALETTE)
    img = Image.new("RGBA", (W, H), PLATE_CREAM + (255,)); d = ImageDraw.Draw(img)
    logo_path = os.path.join(HERE, "..", "brand", "soap-box-rocket-logo-name-2048px.png")
    if os.path.exists(logo_path):
        l = Image.open(logo_path).convert("RGBA"); l.thumbnail((98 * K, 98 * K), Image.LANCZOS)
        img.alpha_composite(l, (8 * K + (98 * K - l.width) // 2, 6 * K + (98 * K - l.height) // 2))
    else:
        d.text((57 * K, 55 * K), "SOAP BOX\nROCKET", font=B(18), fill=INK, anchor="mm", align="center")
    d.line([(112 * K, 14 * K), (112 * K, 96 * K)], fill=M.mix(PLATE_CREAM, (0, 0, 0), 0.35), width=int(1.2 * K))
    M.stencil(img, (122 * K, 18 * K), "NTP-16", B(38), anchor="la", cut=PLATE_CREAM, fill=INK)
    d.text((123 * K, 64 * K), "OSCILLATOR", font=B(13), fill=M.ACCENT, anchor="lm")
    d.text((123 * K, 79 * K), "16 SLOTS · SUB · FM", font=MO(8.2), fill=(0x3a, 0x3d, 0x36), anchor="lm")
    img.paste(M.stripes(136 * K, 6 * K, stripe=int(5 * K)), (122 * K, 98 * K))
    d.rounded_rectangle([1 * K, 1 * K, W - 1 * K, H - 1 * K], radius=5 * K, outline=M.mix(PLATE_CREAM, (0, 0, 0), 0.45), width=2 * K)
    return img.convert("RGB")

if __name__ == "__main__":
    img = draw(); root = os.path.join(HERE, "..")
    os.makedirs(os.path.join(root, "tile"), exist_ok=True)
    img.resize((270, 110), Image.LANCZOS).save(os.path.join(root, "tile", "soundsmode.png"))
    img.resize((540, 220), Image.LANCZOS).save(os.path.join(root, "docs", "images", "sounds-tile.png"))
    print("wrote tile/soundsmode.png (270x110) and docs/images/sounds-tile.png")
