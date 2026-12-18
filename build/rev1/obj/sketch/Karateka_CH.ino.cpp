#include <Arduino.h>
#line 1 "/Users/simonholmes/projects/Karateka_CH/Karateka_CH.ino"
// Karateka, for CHGame.
//
// Fight your way up the warlord Akuma's fortress, past his guards and his
// eagle, to rescue the princess Mariko. The original is Filmote's Pokitto
// game (Press Play On Tape), after Jordan Mechner's; its files are kept in
// original/.
//
// The game keeps the Pokitto's 110 x 88 screen and is drawn in the middle of
// CHGame's 128 x 128 (src/platform/CHGamePlatform.h).
//
// Its pictures do not fit in CHGame's flash: they are in KARATEKA.DAT on the
// SD card (copy sdcard/KARATEKA.DAT to the card's top folder). The art is in
// art/*.png: edit those, then run python3 scripts/make_art.py to rebuild
// KARATEKA.DAT and src/data/Assets.h.

// Arduino finds libraries from the sketch's own includes, so all three are named here.
#include <CHGame.h>
#include <CHGfx.h>
#include <SdSpi.h>

#include "src/Game.h"
#include "src/data/Data.h"
#include "src/utils/Palettes.h"

Game game;


// No card, no file, or the wrong one: say so, and try again every second.

static void sdProblem(Data::Status status) {

    pal::init(Palettes::Game);

    while (true) {

        char line[24];
        snprintf(line, sizeof(line), "SD CARD PROBLEM %u %d", (unsigned)status, (int)Data::detail());

        gfx_wait();
        gfx_resetClip();
        gfx_clear(0);
        text35(4, 36, line, Colour::Red);       // Data::Status, then CHSd's fat::Err
        text35(4, 50, "PUT KARATEKA.DAT, FROM\nTHE GAME'S SDCARD FOLDER,\nIN THE CARD'S TOP FOLDER.", Colour::LightGrey);
        pal::commit();
        gfx_flushAsync();

        delay(1000);
        gfx_wait();
        Data::newFrame();

        status = Data::begin();
        if (status == Data::Status::OK) break;

    }

    pal::init(Palettes::Splash);
    PD::setScreen(CHGamePlatform::Screen::Full);

}

void setup() {

    chgame.boot();
    gfx_begin(GFX_DIV2, GFX_12BPP);
    pal::init(Palettes::Splash);        // the splash's own colours; the game's come in after it
    pal::setCycling(false);             // 14 and 15 are the game's colours, not FX_A/FX_B
    chgame.setFrameRate(40);            // the Pokitto's rate: the game counts frames

    gfx_clear(0);
    gfx_flush();

    Data::Status status = Data::begin();
    if (status != Data::Status::OK) sdProblem(status);

    game.setup();

}

void loop() {

    if (!chgame.nextFrame()) return;
    chgame.pollButtons();

    audio::update();
    gfx_wait();                         // the last frame has gone: the bus and framebuffer are free
    Data::newFrame();                   // and the flush's buffer, which holds blocks read in this frame
    pal::commit();

    PD::applyClip();
    game.loop();                        // the original game updates and draws in one pass

    if (Data::status() != Data::Status::OK) {
        gfx_resetClip();
        Data::Status status = Data::status();
        sdProblem(status);
        pal::init(Palettes::Game);
        return;
    }

    PD::endFrame();                     // the game's part of the screen, or all of it for the splash and story

}
