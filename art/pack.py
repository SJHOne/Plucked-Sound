"""Gathers the rendered pieces into art/images, which is built into the plugin. Usage: pack.py rendered_folder"""
import sys, os
from PIL import Image
src = sys.argv[1]; dst = os.path.join(os.path.dirname(os.path.abspath(__file__)), "images"); os.makedirs(dst, exist_ok=True)
def load(n): i = Image.open(os.path.join(src, n + ".png")).convert("RGBA"); b = Image.new("RGBA", i.size, (0, 0, 0, 255)); b.alpha_composite(i); return b.convert("RGB")
load("plate").save(os.path.join(dst, "window.jpg"), quality=91)            # twice the size of the window as designed
for n in ("chest", "band"): load(n).crop((0, 44 * 2, 2200, 318 * 2)).save(os.path.join(dst, n + ".jpg"), quality=91)
for n in ("on", "off"): Image.open(os.path.join(src, n + ".png")).convert("RGBA").save(os.path.join(dst, n + ".png"))
