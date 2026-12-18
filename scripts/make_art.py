#!/usr/bin/env python3
"""Builds Karateka's art for CHGame from art/: the SD card's data file and the
pictures kept in flash.

    python3 scripts/make_art.py            (from anywhere)

Every picture is a PNG in art/, drawn at the size it appears on the
Pokitto's 110 x 88 screen, named as the game names it (art/arch/Stairs.png is
Asset::Stairs). Edit them freely, then run this again and rebuild the game.

It writes:

- sdcard/KARATEKA.DAT, the file that goes on the SD card, and
  src/data/Assets.h, where each picture is in it. The pictures are far too
  many for CHGame's flash, so they are read from the card as they are
  needed (src/data/Data.cpp).
- src/images/Sprites.h and Sprites.cpp: the few pictures kept in flash
  (art/splash, art/font and art/ui), drawn without the card.
- src/images/Story.cpp: the story's words (art/story/*.txt), wrapped to
  the screen in the game's own lettering (art/font).
- art/sheet.png: every picture at 4x, to look at.

Colours: a PNG may be indexed in the game's palette (PAL below, index 15 =
clear: what scripts/convert_pokitto_art.py writes) or RGB(A): RGB(A) colours
go to the nearest palette colour, and see-through pixels, or magenta
(255, 0, 255), to clear. The splash's pictures (art/splash, Scrambler's: the
Press Play On Tape splash of the CHGame ports) have a palette of their own,
SPLASH_PAL. Pictures in art/backgrounds are drawn behind everything and have
no clear pixels: clear is drawn black.

The file's format (src/data/Data.h reads it):

- Block 0: "KRTK", then a signature of the rest of the file (the game
  refuses a file from another build).
- A background: whole rows of CHGame's framebuffer (64 bytes, 128 pixels,
  two a byte, the left one in the low nibble), the picture at x = 9 with
  black either side, from a block's start. The game streams them straight
  into the framebuffer.
- A picture: a 4-byte header (strips, 0, the bytes it takes in the cache),
  then its strips: each a 4-byte header (the strip's first row, 0, its
  length) and a span sprite (gfx_sprite4's format, colour 15 clear) of some
  of its rows, padded to 4 bytes. A strip never crosses a block: where the
  next one does not fit, a header of zeros (or the block's end) says it is
  in the next block. An ID is block << 7 | offset / 4.
"""

import re
import sys
import zlib
from pathlib import Path

from PIL import Image

ROOT = Path(__file__).resolve().parent.parent
ART = ROOT / "art"
SHEET = ART / "sheet.png"
DAT = ROOT / "sdcard" / "KARATEKA.DAT"
ASSETS_H = ROOT / "src" / "data" / "Assets.h"
SPRITES = ROOT / "src" / "images"

CLEAR = 15

# The game's palette: the Pokitto's palettePico (PICO-8's colours), with 14 and
# 15 changed places: 15 is clear here (the Pokitto's clear was 14, pink), so the
# Pokitto's 15, peach, is 14. The same colours as Palettes::Game in src/utils/Palettes.h.
PAL = [(0, 0, 0), (29, 43, 83), (126, 37, 83), (0, 135, 81), (171, 82, 54), (95, 87, 79), (194, 195, 199),
       (255, 241, 232), (255, 0, 77), (255, 163, 0), (255, 236, 39), (0, 228, 54), (41, 173, 255),
       (131, 118, 156), (255, 204, 170), (255, 0, 255)]

# The splash screen's own colours (Scrambler's, from Dark Trails), as Palettes::Splash.
SPLASH_PAL = [(0, 0, 0), (255, 255, 255), (0, 0, 255), (37, 155, 255), (251, 0, 61), (253, 146, 9),
              (255, 255, 10), (15, 119, 64)] + [(0, 0, 0)] * 7 + [(255, 0, 255)]

FLASH = ("splash", "font", "ui")            # art/<these>: in flash (src/images/Sprites.*)
BACKGROUNDS = "backgrounds"                 # art/backgrounds: whole framebuffer rows on the card

# Where the Pokitto's 110 x 88 screen is on CHGame's 128 x 128 (PD::OX, PD::OY).
OX, OY = 9, 20
FB_STRIDE = 64
BLOCK = 512
STRIP_MAX = BLOCK - 4                       # a strip's header and sprite, in one block

# The story's lettering (art/font): how far on each character moves, as the
# Pokitto's Char_Spacing and Number_Spacing had it. A space is 4.
SPACING = dict(zip("abcdefghijklmnopqrstuvwxyz,.:-", [9, 10, 9, 9, 8, 8, 9, 9, 4, 5, 10, 5, 14, 10, 9, 10, 9, 10, 7,
                                                      8, 10, 11, 16, 10, 11, 9, 6, 8, 6, 4]))
DIGIT_SPACING = [8, 4, 8, 7, 7, 8, 8, 8, 8, 9, 3]   # 0-9 and the time's colon
GLYPH = {**{c: f"Char_{c}" for c in "abcdefghijklmnopqrstuvwxyz"},
         ",": "Char_comma", ".": "Char_period", ":": "Char_colon", "-": "Char_dash"}

STORY_WIDTH = 120                           # the widest a line of the story may be
STORY_LINE = 15                             # from one line's top to the next
STORY_PARAGRAPH = 30                        # ... and to a new paragraph's


def palette_of(path):
    return SPLASH_PAL if path.parent.name == "splash" else PAL


def load_png(path, pal):
    im = Image.open(path)
    if im.mode == "P":
        p = im.getpalette() or []
        if len(p) >= 45 and [tuple(p[i * 3:i * 3 + 3]) for i in range(15)] == pal[:15]:
            return [[im.getpixel((x, y)) & 15 for x in range(im.width)] for y in range(im.height)]
    im = im.convert("RGBA")
    cache = {}

    def colour(p):
        if p not in cache:
            # The nearest of all 16, so a near-magenta (an editor's colour management
            # can turn #FF00FF into #FB00FF) is still clear.
            if p[3] < 128:
                cache[p] = CLEAR
            else:
                cache[p] = min(range(16), key=lambda i: sum((a - b) ** 2 for a, b in zip(p[:3], pal[i])))
        return cache[p]
    return [[colour(im.getpixel((x, y))) for x in range(im.width)] for y in range(im.height)]


def span_rows(pixels):
    """Each row as span4 runs: the number of runs, then (length - 1) << 4 | colour."""
    rows = []
    for row in pixels:
        row = list(row)
        while row and row[-1] == CLEAR:
            row.pop()
        runs = []
        i = 0
        while i < len(row):
            c = row[i]
            n = 1
            while i + n < len(row) and row[i + n] == c and n < 16:
                n += 1
            runs.append(((n - 1) << 4) | c)
            i += n
        rows.append([len(runs)] + runs)
    return rows


def span4(pixels):
    return [len(pixels[0]), len(pixels)] + [b for r in span_rows(pixels) for b in r]


def strips(pixels):
    """The picture's rows in strips of at most STRIP_MAX bytes (header included):
    [(first row, span4 bytes)]."""
    w = len(pixels[0])
    rows = span_rows(pixels)
    out = []
    y = 0
    while y < len(rows):
        n = 0
        size = 4 + 2
        while y + n < len(rows) and size + len(rows[y + n]) <= STRIP_MAX and n < 255:
            size += len(rows[y + n])
            n += 1
        if n == 0:
            sys.exit("a row too long for a strip")
        out.append((y, [w, n] + [b for r in rows[y:y + n] for b in r]))
        y += n
    return out


def pad4(n):
    return (n + 3) & ~3


def c_bytes(data, per_line=24):
    return "\n".join("    " + ", ".join(f"0x{b:02x}" for b in data[i:i + per_line]) + ","
                     for i in range(0, len(data), per_line))


# -----------------------------------------------------------------------------
#  The SD card's file

class DataFile:

    def __init__(self):
        self.data = bytearray(BLOCK)                # block 0: the header, written last

    def align(self, to):
        while len(self.data) % to:
            self.data.append(0)

    def block_room(self):
        return BLOCK - len(self.data) % BLOCK

    def background(self, pixels):
        """Whole framebuffer rows from a block's start; returns (block, rows)."""
        self.align(BLOCK)
        block = len(self.data) // BLOCK
        w = len(pixels[0])
        for row in pixels:
            fb = [0] * 128
            for x in range(w):
                c = row[x]
                fb[OX + x] = 0 if c == CLEAR else c
            self.data += bytes(fb[x] | (fb[x + 1] << 4) for x in range(0, 128, 2))
        return block, len(pixels)

    def picture(self, pixels):
        """A picture's header and strips; returns its ID."""
        parts = strips(pixels)
        cache = 4 + sum(4 + pad4(len(s)) for _, s in parts)
        if cache > 0xFFFF:
            sys.exit("a picture too big for the cache's lengths")

        self.align(4)
        if self.block_room() < 8 + pad4(len(parts[0][1])):
            self.align(BLOCK)                       # the header and the first strip together
        at = len(self.data)
        self.data += bytes([len(parts), 0, cache & 255, cache >> 8])

        for y, s in parts:
            need = 4 + pad4(len(s))
            if self.block_room() < need:
                self.align(BLOCK)                   # zeros: "in the next block"
            self.data += bytes([y, 0, len(s) & 255, len(s) >> 8]) + bytes(s)
            self.align(4)

        block, off = divmod(at, BLOCK)
        if block >= 512:
            sys.exit("the file has passed 512 blocks: an ID can't say where")
        return (block << 7) | (off // 4)

    def finish(self):
        self.align(BLOCK)
        signature = zlib.crc32(bytes(self.data[BLOCK:])) & 0xFFFFFFFF
        self.data[0:8] = b"KRTK" + signature.to_bytes(4, "little")
        return signature


# -----------------------------------------------------------------------------
#  The story

def word_width(word):
    return sum(SPACING[c] for c in word)


def wrap(text):
    """A paragraph's words in lines no wider than STORY_WIDTH. After , . and :
    the character's own spacing is the gap (the Pokitto's text had no space
    there), elsewhere a space (4)."""
    lines = []
    line = []
    for word in text.split():
        bad = [c for c in word if c not in SPACING]
        if bad:
            sys.exit(f"the story's lettering has no {bad[0]!r}")
        trial = line + [word]
        if line and line_width(trial) > STORY_WIDTH:
            lines.append(line)
            line = [word]
        else:
            line = trial
    if line:
        lines.append(line)
    return lines


def line_text(words):
    out = ""
    for i, w in enumerate(words):
        if i and not out.endswith((",", ".", ":")):
            out += " "
        out += w
    return out


def line_width(words):
    t = line_text(words)
    return sum(4 if c == " " else SPACING[c] for c in t)


def story(name):
    """A text file as lines: (x, the gap above, text). A line that is just #
    is the time (Story::TIME)."""
    paragraphs = [p for p in re.split(r"\n\s*\n", (ART / "story" / name).read_text()) if p.strip()]
    out = []
    gap = 0
    for p in paragraphs:
        for raw in p.strip().split("\n"):
            if raw.strip() == "#":
                out.append((0, gap, "#"))
                gap = STORY_LINE
                continue
            for words in wrap(raw):
                t = line_text(words)
                out.append(((128 - line_width(words)) // 2, gap, t))
                gap = STORY_LINE
        gap = STORY_PARAGRAPH
    return out


def story_bytes(lines):
    out = []
    for x, gap, text in lines:
        out += [x, gap] + [ord(c) for c in text] + [0]
    return out + [0xFF]


# -----------------------------------------------------------------------------

def main():
    pngs = sorted(p for p in ART.rglob("*.png") if p != SHEET)
    names = {}
    for p in pngs:
        if not p.stem.isidentifier():
            sys.exit(f"{p.relative_to(ROOT)}: its name is not a C name")
        if p.stem in names:
            sys.exit(f"{p.relative_to(ROOT)} and {names[p.stem].relative_to(ROOT)} have the same name")
        names[p.stem] = p

    flash, card, backgrounds = [], [], []
    for p in pngs:
        group = p.relative_to(ART).parts[0]
        px = load_png(p, palette_of(p))
        (flash if group in FLASH else backgrounds if group == BACKGROUNDS else card).append((p, px))

    # The SD card's file.

    dat = DataFile()
    bg_ids = [(p.stem, *dat.background(px), len(px[0])) for p, px in backgrounds]
    pic_ids = [(p.stem, dat.picture(px), len(px[0]), len(px)) for p, px in card]
    signature = dat.finish()
    DAT.parent.mkdir(parents=True, exist_ok=True)
    DAT.write_bytes(dat.data)

    h = ["// Generated by scripts/make_art.py from art/*.png: do not edit.", "//",
         "// Where each picture is in the SD card's KARATEKA.DAT (src/data/Data.h).", "",
         "#pragma once", "", "#include <stdint.h>", "", "namespace Asset {", "",
         f"    constexpr uint32_t Signature = 0x{signature:08X};",
         f"    constexpr uint16_t Blocks = {len(dat.data) // BLOCK};", "",
         "    // Pictures: block << 7 | offset / 4.", ""]
    for name, i, w, hh in pic_ids:
        h.append(f"    constexpr uint16_t {name} = 0x{i:04X};{' ' * max(1, 30 - len(name))}// {w} x {hh}")
    h += ["", "    // Backgrounds: whole rows of the framebuffer from row 20, from a block's start.", "",
          "    struct Background { uint16_t block; uint8_t rows; };", ""]
    for name, block, rows, w in bg_ids:
        h.append(f"    constexpr Background {name} = {{ {block}, {rows} }};{' ' * max(1, 22 - len(name))}// {w} x {rows}")
    h += ["", "}", ""]
    ASSETS_H.parent.mkdir(parents=True, exist_ok=True)
    ASSETS_H.write_text("\n".join(h))

    # The pictures in flash.

    hh = ["// Generated by scripts/make_art.py from art/splash, art/font and art/ui: do not edit.", "",
          "#pragma once", "", "#include <stdint.h>", "", "namespace Images {", ""]
    cpp = ["// Generated by scripts/make_art.py from art/splash, art/font and art/ui: do not edit.", "",
           '#include "Sprites.h"', "", "namespace Images {", ""]
    flash_bytes = 0
    for p, px in flash:
        data = span4(px)
        flash_bytes += len(data)
        hh.append(f"    extern const uint8_t {p.stem}[];{' ' * max(1, 28 - len(p.stem))}// {len(px[0])} x {len(px)}")
        cpp.append(f"const uint8_t {p.stem}[] = {{\n{c_bytes(data)}\n}};\n")

    # The story's lettering: a glyph and its spacing for each character.
    for g in GLYPH.values():
        if g not in names:
            sys.exit(f"art/font/{g}.png is missing")
    hh += ["", "    // The story's lettering: a-z , . : - (Story::glyph()), and the time's figures.",
           "    extern const uint8_t * const Letters[30];", "    extern const uint8_t LetterSpacing[30];",
           "    extern const uint8_t * const Figures[11];", "    extern const uint8_t FigureSpacing[11];"]
    order = "abcdefghijklmnopqrstuvwxyz,.:-"
    cpp += ["const uint8_t * const Letters[30] = {", "    " + ", ".join(GLYPH[c] for c in order), "};", "",
            "const uint8_t LetterSpacing[30] = {", "    " + ", ".join(str(SPACING[c]) for c in order), "};", "",
            "const uint8_t * const Figures[11] = {",
            "    " + ", ".join(f"Char_{d}" for d in range(10)) + ", Char_colon2", "};", "",
            "const uint8_t FigureSpacing[11] = {", "    " + ", ".join(map(str, DIGIT_SPACING)), "};", ""]
    hh += ["", "}", ""]
    cpp += ["}", ""]
    (SPRITES / "Sprites.h").write_text("\n".join(hh))
    (SPRITES / "Sprites.cpp").write_text("\n".join(cpp))

    # The story.

    intro, ending, time = story("intro.txt"), story("ending.txt"), story("time.txt")
    sc = ["// Generated by scripts/make_art.py from art/story/*.txt: do not edit.", "//",
          "// Each line: its x, the gap above it (pixels), its characters, 0. The end: 0xFF.",
          "// A line of # is the time.", "", '#include "Story.h"', "", "namespace Story {", ""]
    for name, lines in (("Intro", intro), ("Ending", ending), ("Time", time)):
        data = story_bytes(lines)
        height = sum(g for _, g, _ in lines) + STORY_LINE
        sc.append(f"// {len(lines)} lines, {height} pixels.")
        for _, _, t in lines:
            sc.append(f"//   {t}")
        sc += [f"const uint8_t {name}[] = {{", c_bytes(data), "};",
               f"const int16_t {name}Height = {height};", ""]
    sc += ["}", ""]
    (SPRITES / "Story.cpp").write_text("\n".join(sc))

    # A sheet of every picture, 4x, on grey, to look at.

    everything = [(p, px) for p, px in flash + card + backgrounds]
    x = y = rowh = 0
    W = 330
    place = []
    for p, px in everything:
        w, hh_ = len(px[0]), len(px)
        if x + w > W:
            x, y, rowh = 0, y + rowh + 3, 0
        place.append((p, px, x, y))
        x += w + 3
        rowh = max(rowh, hh_)
    sheet = Image.new("RGB", (W, y + rowh), (90, 90, 90))
    for p, px, ox, oy in place:
        pal = palette_of(p)
        for yy, row in enumerate(px):
            for xx, c in enumerate(row):
                if c != CLEAR:
                    sheet.putpixel((ox + xx, oy + yy), pal[c])
    sheet.resize((sheet.width * 4, sheet.height * 4), Image.NEAREST).save(SHEET)

    card_bytes = sum(4 + sum(4 + pad4(len(s)) for _, s in strips(px)) for _, px in card)
    print(f"{DAT.relative_to(ROOT)}: {len(dat.data) // BLOCK} blocks ({len(dat.data)} bytes): "
          f"{len(card)} pictures ({card_bytes} bytes), {len(backgrounds)} backgrounds. Signature {signature:08X}")
    print(f"In flash: {len(flash)} pictures, {flash_bytes} bytes. Story: {len(intro)} + {len(ending)} + "
          f"{len(time)} lines. Sheet: {SHEET.relative_to(ROOT)}")


if __name__ == "__main__":
    main()
