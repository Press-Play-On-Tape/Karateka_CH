#!/bin/sh
# Plays Karateka on this computer (not the board): an autopilot through the
# whole game, saving a frame of each screen to scripts/host_test/shots/*.ppm
# (and .png, 2x, if python3 has Pillow). It reads sdcard/KARATEKA.DAT as the card.
#
#     sh scripts/host_test/run.sh [frames]        (from anywhere)
#
# inc/ and host.cpp stand in for CHGame, CHGfx and CHSd, enough to see the layout.
set -e
cd "$(dirname "$0")"
rm -rf shots; mkdir -p shots
clang++ -std=c++17 -O1 -g -fsanitize=undefined -fno-sanitize-recover=undefined -Wno-everything -DDATA_TRACE -DHOST_TEST \
    -Iinc -I../.. main.cpp host.cpp $(find ../../src -name '*.cpp') -o karateka_host
./karateka_host "${1:-60000}"
python3 -c "
import glob
from PIL import Image
for p in glob.glob('shots/*.ppm'): Image.open(p).resize((256, 256), Image.NEAREST).save(p[:-4] + '.png')
" 2>/dev/null || true
