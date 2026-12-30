#!/usr/bin/env python3
"""Draws the app's icon, a microphone, in the four sizes a package needs (assets/*.png). Needs pillow."""
import os
from PIL import Image, ImageDraw

OUT = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), "assets")
big = Image.new("RGBA", (704, 704))
d = ImageDraw.Draw(big)
for y in range(704):                                     # from orange to pink
    k = y / 703
    d.line([(0, y), (703, y)], fill=(int(245 - 25 * k), int(140 - 90 * k), int(60 + 80 * k), 255))
mask = Image.new("L", big.size)
ImageDraw.Draw(mask).rounded_rectangle((24, 24, 680, 680), 150, fill=255)
big.putalpha(mask)
d.rounded_rectangle((272, 140, 432, 400), 80, fill="white")
d.arc((212, 240, 492, 480), 0, 180, fill="white", width=34)
d.rectangle((335, 470, 369, 550), fill="white")
d.rounded_rectangle((262, 534, 442, 568), 17, fill="white")
for name, size in (("tile_icon", 176), ("icon", 84), ("app_pane", 84), ("mini", 80)):
    inner = round(size * 0.74)                           # the car's own icons leave room around them
    out = Image.new("RGBA", (size, size))
    out.paste(big.resize((inner, inner), Image.LANCZOS), ((size - inner) // 2, (size - inner) // 2))
    out.save(os.path.join(OUT, name + ".png"))
