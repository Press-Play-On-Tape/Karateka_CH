#!/usr/bin/env python3
"""Makes art/**/*.png from the Pokitto originals in original/ (run once).

    python3 scripts/convert_pokitto_art.py [--force] [name ...]

The Pokitto game kept its sprites as C arrays (original/src/images/**/*.h:
width, height, then two pixels a byte, the left one in the high nibble) and
its full-screen pictures as files on the SD card (original/music/*.img, the
same layout). This writes each image the game uses as a PNG, indexed in the
game's palette (PAL in scripts/make_art.py), at the size it is drawn.

The Pokitto's see-through colour was 14 (pink); here it is 15 (magenta) and
the Pokitto's 15, peach, is 14. Pictures drawn behind everything else
(art/backgrounds/) have no see-through pixels: the Pokitto showed black
through them, so black they are.

It never overwrites a PNG already in art/ unless you name it or pass
--force, so your edits are safe.
"""
import argparse
import re
import sys
from pathlib import Path

from PIL import Image

ROOT = Path(__file__).resolve().parent.parent
SRC = ROOT / "original" / "src" / "images"
IMG = ROOT / "original" / "music"
ART = ROOT / "art"

sys.path.insert(0, str(Path(__file__).resolve().parent))
from make_art import PAL, CLEAR  # noqa: E402

# Pokitto colour -> this game's colour: 14 and 15 change places.
def ch(c):
    return {14: 15, 15: 14}.get(c, c)


# The images the game draws, by the folder they go in. The Pokitto's arrays
# (Images::Player[] ...) are rebuilt from these names in src/images/Images.cpp.
GROUPS = {
    "arch": ["Arch_LH1", "Arch_LH3", "Arch_LH4", "Arch_LH5", "Arch_LH6", "Arch_LH7",
             "Arch_RH1", "Arch_RH3", "Arch_RH4", "Arch_RH5", "Arch_RH6", "Stairs"]
            + [f"Arch_LH5_{i}" for i in range(1, 7)] + [f"Arch_RH5_{i}" for i in range(1, 7)]
            + [f"Arch_Door_{i:02d}" for i in range(4)],
    "scenery": ["Backdrop_00", "Backdrop_01", "Backdrop_02", "Crevice", "Floor_Blue", "Floor_Brown",
                "Floor_Purple", "TheEnd", "Character_00", "Character_01", "Character_02"],
    "eagle": ["Eagle_00", "Eagle_01", "Eagle_02", "Eagle_03", "Eagle_Shadow"],
    "emperor": ["Emperor", "EmperorArmNormal", "EmperorArmOut"],
    "princess": ["Princess_Falling_00", "Princess_Falling_01", "Princess_Falling_02", "Princess_Kissing",
                 "Princess_Lying", "Princess_Seat", "Princess_Sitting_Body", "Princess_Sitting_LookingDown",
                 "Princess_Sitting_LookingUp", "Princess_Standing", "Princess_Turning", "Princess_Walking_00",
                 "Princess_Walking_01", "Princess_Walking_02", "Princess_Walking_Top"],
    "ui": ["ArrowLeft", "ArrowRight", "Bam", "ButtonA", "ButtonB", "ButtonC", "ButtonDown", "ButtonRight",
           "ButtonUp"],
    "font": [f"Char_{c}" for c in "abcdefghijklmnopqrstuvwxyz0123456789"]
            + ["Char_comma", "Char_period", "Char_colon", "Char_dash", "Char_colon2"],
}

# The fighters: every frame the Pokitto's arrays name (Images::Player[] ...).
FIGHTERS = {
    "fighters/player": r"^(Player_(?!3[2-9]|4[01])\d\d|Player_00_Idle_\d\d|Fullbody\d+)$",   # not 32 - 41: no table names them
    "fighters/enemyOne": r"^EnemyOne_\d\d$",
    "fighters/enemyTwo": r"^EnemyTwo_\d\d$",
    "fighters/enemyThree": r"^EnemyThree_\d\d$",
    "fighters/enemyCommon": r"^EnemyCommon_\d\d(_Idle_\d\d)?$",
}

# The full-screen pictures the Pokitto read from its SD card (readImage()).
# karate03.img, the Pokitto's splash, is not used: the splash is Scrambler's.
BACKGROUNDS = {"Title": "karate01.img", "Castle": "karate02.img", "Mountain": "karate04.img",
               "Dojo": "karate05.img"}


def parse_headers():
    """Every uint8_t array in original/src/images: name -> (w, h, data)."""
    found = {}
    for h in sorted(SRC.rglob("*.h")):
        if "Chars8bpp" in h.parts:
            continue                                    # an 8-bit copy of the font the game never used
        text = re.sub(r"//[^\n]*", "", h.read_text(errors="replace"))
        for m in re.finditer(r"uint8_t\s+(\w+)\s*\[\s*\]\s*=\s*\{(.*?)\}", text, re.S):
            nums = [int(x, 0) for x in re.findall(r"0x[0-9a-fA-F]+|\d+", m.group(2))]
            if len(nums) < 2:
                continue
            w, hh = nums[0], nums[1]
            data = nums[2:]
            if len(data) != ((w + 1) // 2) * hh:
                continue                                # a table, not a picture
            found[m.group(1)] = (w, hh, data)
    return found


def pixels(w, h, data):
    stride = (w + 1) // 2
    return [[(data[y * stride + x // 2] >> (0 if x & 1 else 4)) & 15 for x in range(w)] for y in range(h)]


def save(path, px):
    im = Image.new("P", (len(px[0]), len(px)))
    flat = []
    for c in PAL:
        flat += list(c)
    im.putpalette(flat + [0] * (768 - len(flat)))
    im.putdata([c for row in px for c in row])
    path.parent.mkdir(parents=True, exist_ok=True)
    im.save(path, transparency=CLEAR)


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--force", action="store_true", help="overwrite PNGs already in art/")
    ap.add_argument("names", nargs="*", help="only these images (overwritten)")
    a = ap.parse_args()

    headers = parse_headers()
    jobs = []                                           # (path, pixels)

    for group, names in GROUPS.items():
        for n in names:
            if n not in headers:
                sys.exit(f"{n} is not in original/src/images")
            w, h, d = headers[n]
            jobs.append((ART / group / f"{n}.png", [[ch(c) for c in row] for row in pixels(w, h, d)]))

    for group, pattern in FIGHTERS.items():
        names = sorted(n for n in headers if re.match(pattern, n))
        for n in names:
            w, h, d = headers[n]
            jobs.append((ART / group / f"{n}.png", [[ch(c) for c in row] for row in pixels(w, h, d)]))

    for n, f in BACKGROUNDS.items():
        raw = (IMG / f).read_bytes()
        w, h = raw[0], raw[1]
        px = pixels(w, h, list(raw[2:2 + ((w + 1) // 2) * h]))
        jobs.append((ART / "backgrounds" / f"{n}.png", [[0 if c == 14 else ch(c) for c in row] for row in px]))

    written = skipped = 0
    for path, px in jobs:
        if a.names and path.stem not in a.names:
            continue
        if path.exists() and not (a.force or a.names):
            skipped += 1
            continue
        save(path, px)
        written += 1
    print(f"{written} written, {skipped} kept (already in art/)")


if __name__ == "__main__":
    main()
