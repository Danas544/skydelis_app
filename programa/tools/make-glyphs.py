#!/usr/bin/env python3
"""src/glyphs.h: the letters of the driver display's picture, drawn from Roboto Flex (SIL OFL 1.1) as 4-bit grey. Needs pillow.
python tools/make-glyphs.py"""
import os
from PIL import Image, ImageDraw, ImageFont
HERE = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
TEXT = " !%()+,-./0123456789:€–„“…" + "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz" + "ĄČĘĖĮŠŲŪŽąčęėįšųūž" + "&'\""
NUM = " 0123456789,:-–"
# name, size, weight, width: the large figures are light and wide, as on an instrument
FONTS = [("SMALL", 22, 480, 100, TEXT), ("TEXT", 26, 600, 104, TEXT), ("HEAD", 38, 560, 112, TEXT), ("LARGE", 62, 480, 116, NUM), ("HUGE", 114, 370, 116, NUM), ("CLOCK", 146, 340, 116, NUM)]
def say(name, size, weight, wide, chars, at, data, table):
    f = ImageFont.truetype(os.path.join(HERE, "fonts", "RobotoFlex.ttf"), size)
    f.set_variation_by_axes([min(144, size), weight, 0, wide] + [a["default"] for a in f.get_variation_axes()[4:]])
    first = len(table)
    for c in sorted(set(chars)):
        x0, y0, x1, y1 = f.getbbox(c, anchor="ls"); w, h = max(0, x1 - x0), max(0, y1 - y0)
        if c == " ": w = h = 0
        im = Image.new("L", (max(1, w), max(1, h)), 0); ImageDraw.Draw(im).text((-x0, -y0), c, font=f, fill=255, anchor="ls")
        px = list(im.getdata()) if w and h else []
        table.append((ord(c), len(data), w, h, x0, y0, round(f.getlength(c) * 16)))
        px = [(p * 15 + 127) // 255 for p in px] + [0] * (len(px) % 2)
        data += bytes(px[i] | px[i + 1] << 4 for i in range(0, len(px), 2))
    return (name, first, len(table) - first)
data, table = bytearray(), []
fonts = [say(*f, 0, data, table) for f in FONTS]
with open(os.path.join(HERE, "src", "glyphs.h"), "w", encoding="utf-8", newline="\n") as o:
    o.write("/* made by tools/make-glyphs.py from Roboto Flex, (c) The Roboto Flex Project Authors, SIL Open Font License 1.1: see licenses/RobotoFlex.txt */\n")
    o.write("enum { %s };\n" % ", ".join(n for n, _, _ in fonts))
    o.write("typedef struct { unsigned short code; unsigned at; short w, h, x, y, advance; } glyph;      /* advance in sixteenths of a point */\n")
    o.write("static const struct { unsigned short first, many; } FONT[] = { %s };\n" % ", ".join("{ %d, %d }" % (a, n) for _, a, n in fonts))
    o.write("static const glyph GLYPH[] = {\n" + "".join("  { %d, %d, %d, %d, %d, %d, %d },\n" % g for g in table) + "};\n")
    o.write("static const unsigned char GREY[] = {\n" + "".join(",".join(map(str, data[i:i + 40])) + ",\n" for i in range(0, len(data), 40)) + "};\n")
print(len(table), "letters,", len(data), "bytes")
