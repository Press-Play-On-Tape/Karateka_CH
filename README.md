# Karateka for CHGame

The evil warlord Akuma holds the princess Mariko in his clifftop fortress. Alone and unarmed, fight your way past his guards and his eagle to rescue her.

This is Press Play On Tape's Pokitto remake of Jordan Mechner's Karateka, ported to CHGame. The Pokitto project is kept in [original/](original/).

- Code and graphics: Filmote (Press Play On Tape)
- Splash screen: Press Play On Tape's, from Regicide for CHGame

## The SD card

The game's pictures don't fit in CHGame's 50 KB of flash, so they live on the SD card in one file:

**Copy [sdcard/KARATEKA.DAT](sdcard/) to the top level (root) of the card.** The game also finds it in a folder called `SDCARD` at the top level, in case the whole folder was copied.

- The card must be FAT16 or FAT32, which is how cards up to 32 GB come. A 64 GB or larger card is exFAT and must be reformatted as FAT32.
- The file goes with the game that was built with it. After changing the art and rebuilding, copy the new file to the card too: an older or newer file is refused.

If something is wrong, the game shows **SD CARD PROBLEM** and two numbers, and tries again every second:

| First number | Meaning | Second number (from the SD library) |
|---|---|---|
| 1 | No card the game can read | -1: the card didn't answer. -10: not FAT16 / FAT32. -11: exFAT, so reformat as FAT32 |
| 2 | The file isn't there | -12: no `KARATEKA.DAT` at the top level or in `SDCARD/`. -13: the file is in more than 4 pieces, so copy it to a freshly formatted card |
| 3 | The file doesn't match the program | 2: it's from another build, so copy the `KARATEKA.DAT` made with this build (or install the build made with that file). 1: it isn't this game's file at all |
| 4 | The card stopped answering while reading | |

The `.chgame` cart carries only the program, so players need the file from this folder as well.

## Controls

| Button | Title | Fighting | Dojo |
|---|---|---|---|
| D-pad | | LEFT / RIGHT: step back / forward; RIGHT while standing: run. DOWN: fight ready. UP: stand upright (again: bow) | As fighting |
| A | Start | Kick: hold A, then UP high, RIGHT medium, DOWN low. Skip a scene or the story | Kick |
| B | The dojo (the practice room) | Punch, the same way | Punch |
| SELECT | | Skip the fight (the Pokitto's C) | Back to the title |
| START | | Same as SELECT. Hold it for 3 s to go back to the CHGame menu | Same |

The Pokitto's C button is SELECT (or START) here. The title says **B-DOJO** (it said C-DOJO), and the dojo's button picture is an S.

## Art and words

Every picture is a PNG in [art/](art/), at the size it is drawn:

- `art/backgrounds/`: the full-screen pictures (title, castle, dojo) and the mountain behind the fights;
- `art/fighters/`, `art/arch/`, `art/eagle/`, `art/emperor/`, `art/princess/`, `art/scenery/`: everything else in the scenes;
- `art/font/`: the story's lettering; `art/ui/`: the health arrows, the hit flash and the dojo's buttons; `art/splash/`: the splash screen.

The story is in text files: [art/story/intro.txt](art/story/intro.txt), [art/story/ending.txt](art/story/ending.txt) and [art/story/time.txt](art/story/time.txt) (a line of `#` there is the time the game took). They are wrapped to the screen when the data is built; a blank line starts a new paragraph.

After editing any of them, rebuild the data file, then the game:

```
python3 scripts/make_art.py
sh scripts/build.sh
```

`make_art.py` writes `sdcard/KARATEKA.DAT` and [src/data/Assets.h](src/data/Assets.h) (where each picture is in the file), the flash pictures and story ([src/images/Sprites.cpp](src/images/Sprites.cpp), [src/images/Story.cpp](src/images/Story.cpp)), plus `art/sheet.png`, every picture at 4×, so you can check the result.

- **Transparency:** magenta (#FF00FF) is see-through. Fully transparent pixels work too.
- **Colours:** the game uses the Pokitto's 16-colour palette (`PAL` in `scripts/make_art.py`). Any other colour becomes the nearest of those. Colour 14, the Pokitto's see-through pink, is shown as magenta. To pick colours in an editor, use [art/palette/Karateka.clr](art/palette/) (the Mac colour picker: Colour Palettes tab, menu > Open..., or copy it to `~/Library/Colors`) or `Karateka.ase` (Photoshop, Aseprite, Affinity, Pixelmator). `Karateka_Splash.*` hold the splash's colours. If you change `PAL`, run `python3 scripts/make_swatches.py` to remake them.
- **The third guard and Akuma** are drawn from the other guards' pictures, recoloured as the Pokitto did it (`EnemyThreeColours` and `EmperorColours` in [src/images/Images.cpp](src/images/Images.cpp)).
- **Splash screen:** the `Splash_*` images come from Regicide for CHGame and use its palette, `SPLASH_PAL`.

`scripts/convert_pokitto_art.py` made the first PNGs from the Pokitto originals. It never overwrites a PNG already in art/ unless you name it or pass `--force`, so your edits are safe.

## Sound

CHGame has one buzzer and plays one note at a time. The Pokitto streamed its music from the SD card as samples. Here each tune is the recording's melody, followed note by note by `scripts/make_sounds.py` (into [src/sounds/Themes.h](src/sounds/Themes.h)), and each effect is shaped like the sample it replaces ([src/sounds/Sounds.h](src/sounds/Sounds.h)).

## Screen layout

The Pokitto's game drew a 110 × 88 picture, doubled to fill its screen. Here the game keeps that picture, in the middle of CHGame's 128 × 128 with a black border, so it plays the same. Only that part of the screen is sent to the panel during play, and the rows above and below it hold the picture cache.

The splash and the story use the whole screen. The Pokitto wrote the story on its 220 × 176 screen in the game's own lettering. Here the same lettering is re-wrapped to 128 pixels, and the ending scrolls past (it was one page) before the time is shown.

The layout is in [src/platform/CHGamePlatform.h](src/platform/CHGamePlatform.h).

## Changes from the Pokitto version

- **The pictures are read from the SD card as they're needed.** The fighters, arches and scenery are kept in a cache, in RAM and in the screen rows above and below the game. In a fight, most frames read nothing from the card apart from the mountain behind it, which is streamed from the card every frame in about 1.5 ms. The title, castle and dojo pictures are streamed the same way, in about 2.5 ms.
- **The tunes and effects** are buzzer versions of the Pokitto's samples (see Sound).
- **The dojo** is reached with B on the title, and left with SELECT (or START). Its text is in CHGame's 3 × 5 font, re-wrapped to fit.
- **The ending** scrolls, at 20 frames a second, for about as long as the Pokitto showed it. A skips to the time.
- **The third guard's turned-round stances** drew no head (or garbage) on the Pokitto. They now draw like the other guards'. A blow that reaches a fighter in a stance past the end of the striking table now misses, where the Pokitto read past the table.
- **The princess's floor lines** used whatever colour had been set last. They are now always the fight's grey, as they were in play.

## Building

Open `Karateka_CH.ino` in the Arduino IDE with the CHGame board package, then choose board Rev0 or Rev1. Or, without the IDE:

```
sh scripts/build.sh            # both boards; or rev0 / rev1
```

This uses the board package's own compiler and settings. It writes `build/rev0/Karateka_CH.bin` and `build/rev1/Karateka_CH.bin`. The game uses about 42 KB of the 50.9 KB of flash and 13.8 KB of the 18.4 KB of RAM (the rest is the stack). The RAM part of the picture cache is `RAM_ARENA_SIZE` in [src/data/Data.cpp](src/data/Data.cpp).

To pack both into `build/Karateka_CH.chgame` for the SD card menu:

```
python3 scripts/make_chgame.py
```

The menu picture is [docs/cart.png](docs/cart.png), made from the title screen by `python3 scripts/make_cart.py` after a host test run. The package includes the [LICENSE](LICENSE) (BSD 3-Clause, from the Pokitto original).

## Testing on a computer

```
sh scripts/host_test/run.sh [frames]
```

This plays the game on a Mac with stand-ins for the CHGame libraries, reading `sdcard/KARATEKA.DAT` as the card. It stops on any undefined behaviour, bad colour or card error. It:

- checks that the card file is found at the top level and in `SDCARD/`, and that a missing one is reported;
- runs an autopilot through the splash, the title, the dojo, the story and every scene and fight of the game (it can't lose, and skips a fight that goes on too long), to the ending and back to the title;
- saves a frame of each to `scripts/host_test/shots/`, and reports how often each screen reads the card.
