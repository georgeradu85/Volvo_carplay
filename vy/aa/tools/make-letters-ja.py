#!/usr/bin/env python3
"""Writes assets/letters-ja.bin: the Japanese letters for the street on the driver display's line (src/strip.c), which the
letters of src/letters.h lack: kana, all kanji of Shift JIS (cp932: JIS levels 1 and 2 and the NEC and IBM ones, such as
those of many place names) and the full-width signs. The app reads the file at the first such letter; without it they
are question marks, as before.  python tools/make-letters-ja.py <NotoSansJP-Medium.otf>. Needs pillow.
The font is Noto Sans JP Medium of github.com/notofonts/noto-cjk (Sans/SubsetOTF/JP), SIL Open Font License 1.1.

The file, little-endian:
  "AAL1", u16 height (that of the small letters of letters.h), u16 count,
  count x { u16 code, u16 step, u32 at }, in the order of code, as `letter` in letters.h, at counted from the shades,
  then the shades: each letter (step + 2) x height points of 0 to 15, two to a byte, rows from the top."""
import os
import re
import struct
import sys
from PIL import Image, ImageDraw, ImageFont
HERE = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
HIGH, BASE = 32, 24                                    # as the small letters of make-letters.py
SIZE = 22                                              # the tops of the kanji as high as those of Roboto's capitals


def shades(im):
    v = [(p + 8) // 17 for p in im.tobytes()]
    if len(v) % 2: v.append(0)
    return [v[i] | v[i + 1] << 4 for i in range(0, len(v), 2)]


def wanted():
    codes = set(range(0xFF61, 0xFFA0))                 # half-width kana
    for lead in list(range(0x81, 0xA0)) + list(range(0xE0, 0xFD)):
        for trail in list(range(0x40, 0x7F)) + list(range(0x80, 0xFD)):
            try: s = bytes((lead, trail)).decode("cp932")
            except UnicodeDecodeError: continue
            if len(s) == 1 and not 0xE000 <= ord(s) <= 0xF8FF: codes.add(ord(s))    # not the private use area
    t = open(os.path.join(HERE, "src", "letters.h"), encoding="utf-8").read()
    have = {int(c) for c in re.findall(r"\{ (\d+), \d+, \d+ \}", t[t.index("letter small["):t.index("small_shade[")])}
    return sorted(c for c in codes if c not in have and c <= 0xFFFF)     # those of letters.h are found there first


def main(path):
    font = ImageFont.truetype(path, SIZE)
    box = font.getmask(chr(0xFFFF)); box = (box.size, bytes(box))
    data, table, lacks = [], [], []
    for c in wanted():
        m = font.getmask(chr(c))
        if (m.size, bytes(m)) == box and c != 0x3000: lacks.append(c); continue      # the ideographic space is empty as it should be
        w = max(1, round(font.getlength(chr(c)))) + 2  # a point on each side for what sticks out
        im = Image.new("L", (w, HIGH), 0)
        ImageDraw.Draw(im).text((1, BASE), chr(c), 255, font, "ls")
        table.append((c, w - 2, len(data)))
        data += shades(im)
    if len(table) < 7000: sys.exit("not the whole font: %d letters, it lacks %d" % (len(table), len(lacks)))
    out = os.path.join(HERE, "assets", "letters-ja.bin")
    with open(out, "wb") as f:
        f.write(b"AAL1" + struct.pack("<HH", HIGH, len(table)))
        for t in table: f.write(struct.pack("<HHI", *t))
        f.write(bytes(data))
    print("%d letters, %d bytes, %d not in the font: %s" % (len(table), os.path.getsize(out), len(lacks), " ".join("%04X" % c for c in lacks[:20])))


main(sys.argv[1])
