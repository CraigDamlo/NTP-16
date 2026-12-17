#!/usr/bin/env python3
"""Post-build: draw every switch caption (and the LFO Shape pictures) INTO the segment button pictures.

The SDK puts a switch's captions in separate Label / Image entries layered over the segment buttons. On the MPC
hardware those layers drew nothing (every switch showed blank buttons). A Button's own picture does draw, so this
gives each switch its own copy of the radio definition whose segment pictures already contain the caption, and
removes the caption entries and the invisible tap buttons (the segment buttons take the taps themselves).

    python3 tools/bake_captions.py "<built plugin folder>/Plugin Skins" [path/to/TitilliumWeb-Regular.ttf]

Run it AFTER wave_icons.py and patch_skin.py (it reads the Label / Image entries they leave behind).
"""
import copy, json, os, re, sys
from PIL import Image, ImageDraw, ImageFont

FONTS = ["TitilliumWeb-Regular.ttf", "/usr/share/fonts/truetype/liberation/LiberationSansNarrow-Regular.ttf",
         "/usr/share/fonts/truetype/dejavu/DejaVuSansCondensed.ttf"]
S = 4   # supersampling

def rgba(s): s = s.lstrip("#"); return (int(s[2:4], 16), int(s[4:6], 16), int(s[6:8], 16), int(s[0:2], 16))
def slug(s): return re.sub(r"[^a-z0-9]+", "_", s.lower()).strip("_")

def caption_layer(size, text=None, icon=None, height=22.0, colour="ffece3c6", font=None):
    w, h = size
    if icon:                                     # a ready-made picture, same size as the segment
        return Image.open(icon).convert("RGBA").resize(size, Image.LANCZOS)
    im = Image.new("RGBA", (w * S, h * S), (0, 0, 0, 0)); d = ImageDraw.Draw(im)
    f = ImageFont.truetype(font, int(round(height * S)))
    d.text((w * S / 2, h * S / 2), text, font=f, fill=rgba(colour), anchor="mm")
    return im.resize(size, Image.LANCZOS)

def main():
    skin = sys.argv[1].rstrip("/")
    fonts = ([sys.argv[2]] if len(sys.argv) > 2 else []) + [os.path.join(os.path.dirname(os.path.abspath(__file__)), FONTS[0])] + FONTS[1:]
    font = next((f for f in fonts if os.path.exists(f)), None)
    if not font: sys.exit("bake_captions: no font found")
    tui = json.load(open(skin + "/TUI.json"))
    cdefs = tui["pageData"]["componentDefinitions"]["localComponentDefinitions"]
    byKey = {d["key"]: d for d in cdefs}
    made, new_defs = 0, {}
    for tab in tui["pageData"]["tabs"]:
        comps = tab["componentDefinition"]["componentsData"]
        drop = set()
        for c in comps:
            cd = c["componentData"]; m = re.fullmatch(r"radio(\d)", cd["type"])
            if not m: continue
            n, name = int(m.group(1)), cd["name"]; caps = {}
            for k in comps:
                kd = k["componentData"]; mm = re.fullmatch(re.escape(name) + r" seg (\d)", kd["name"])
                if mm and kd["type"] in ("Label", "Image"): caps[int(mm.group(1))] = kd
            if len(caps) != n: sys.exit("bake_captions: %s has %d captions, expected %d" % (name, len(caps), n))
            sig = [caps[i]["data"].get("text") or caps[i]["data"]["image"] for i in range(n)]
            ident = "lfo_shape" if re.fullmatch(r"LFO\d Shape", name) else slug(name)
            key = "radio%d %s" % (n, ident)
            if key not in new_defs:
                d = copy.deepcopy(byKey["radio%d" % n]); d["key"] = key; segs = []
                for b in d["value"]["componentsData"]:
                    bd = b["componentData"]
                    if bd["type"] != "Button": continue
                    i = bd["data"]["buttonId"]; on, off = bd["data"]["onImage"], bd["data"]["offImage"]
                    cap = caps[i]["data"]; kw = {}
                    if caps[i]["type"] == "Label":
                        ts = cap["textStyle"]; kw = dict(text=cap["text"], height=ts["font"]["height"], colour=ts["colour"])
                    else:
                        kw = dict(icon=os.path.join(skin, cap["image"]))
                    for src, tag in ((on, "on"), (off, "off")):
                        base = Image.open(os.path.join(skin, src)).convert("RGBA")
                        base.alpha_composite(caption_layer(base.size, font=font, **kw))
                        fn = "cap_%s_%d_%s.png" % (ident, i, tag); base.save(os.path.join(skin, fn))
                        bd["data"]["onImage" if tag == "on" else "offImage"] = fn
                new_defs[key] = d
            cd["type"] = key; made += 1
            for k in comps:
                if re.fullmatch(re.escape(name) + r" seg \d( tap)?", k["componentData"]["name"]): drop.add(id(k))
        tab["componentDefinition"]["componentsData"] = [k for k in comps if id(k) not in drop]
    for k, d in new_defs.items(): cdefs.append(d)
    open(skin + "/TUI.json", "w").write(json.dumps(tui, indent=4))
    print("bake_captions: %d switches now carry their captions in the button pictures (%d new definitions)" % (made, len(new_defs)))

if __name__ == "__main__": main()
