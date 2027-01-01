#!/usr/bin/env python3
"""Makes the icons (needs Pillow) -> assets/*.png.

The unit scales the whole canvas, so a drawing that fills it looks far bigger than the icons beside it. Every app keeps to the sizes below."""
import os
from PIL import Image, ImageDraw

HERE = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SIZES = {"app_pane": (84, 56), "icon": (84, 56), "mini": (80, 54), "tile_icon": (176, 120)}      # canvas, drawing (68 %)


def draw():
    """two dials, and between them what the app puts there"""
    big = Image.new("RGBA", (1024, 1024), (0, 0, 0, 0))
    d = ImageDraw.Draw(big)
    d.ellipse([12, 12, 1012, 1012], fill="#12303f")
    for x in (236, 788):
        d.arc([x - 140, 372, x + 140, 652], 130, 410, fill="#8fc7e8", width=40)
    d.rounded_rectangle([392, 352, 632, 672], 44, fill="#f3b34c")
    d.line([512, 424, 512, 520, 576, 560], fill="#12303f", width=34, joint="curve")
    return big


def fit(pic, canvas, size):
    """the picture without its empty edges, its longer side `size`, in the middle of an empty canvas"""
    pic = pic.crop(pic.getchannel("A").getbbox())
    k = size / max(pic.size)
    pic = pic.resize((round(pic.width * k), round(pic.height * k)), Image.LANCZOS)
    im = Image.new("RGBA", (canvas, canvas), (0, 0, 0, 0))
    im.alpha_composite(pic, ((canvas - pic.width) // 2, (canvas - pic.height) // 2))
    return im


for name, (canvas, size) in SIZES.items():
    fit(draw(), canvas, size).save(os.path.join(HERE, "assets", name + ".png"))
