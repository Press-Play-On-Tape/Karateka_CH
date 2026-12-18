#include "CHGamePlatform.h"
#include "../data/Data.h"

namespace CHGamePlatform {

    // -------------------------------------------------------------------------
    //  Buttons

    Buttons Core::buttons;
    uint32_t &Core::frameCount = chgame.frameCount;

    void Buttons::pollButtons() {

        const uint8_t now = chgame.buttons();
        static const uint8_t masks[NUM_BTN] = {
            LEFT_BUTTON, UP_BUTTON, RIGHT_BUTTON, DOWN_BUTTON, A_BUTTON, B_BUTTON, START_BUTTON | SELECT_BUTTON
        };

        for (uint8_t i = 0; i < NUM_BTN; i++) {

            if (now & masks[i]) {
                if (states[i] == 0xFFFF) states[i] = 0;
                if (states[i] < 0xFFFE) states[i]++;
            }
            else {
                states[i] = (states[i] != 0 && states[i] != 0xFFFF) ? 0xFFFF : 0;
            }

        }

    }


    // -------------------------------------------------------------------------
    //  Display

    Screen Display::current = Screen::Full;
    bool Display::borderShown = false;

    void Display::setScreen(Screen s) {

        if (s == current) return;
        current = s;

        if (s == Screen::Full) {
            gfx_resetClip();
            Data::screenFull();             // the cache's rows are about to be shown
        }
        else {
            gfx_resetClip();
            gfx_clear(0);                   // the border (and the cache's rows) black, sent once (endFrame()); gfx_clear() keeps to the clip
            gfx_setClip(OX, OY, Width, Height);
            borderShown = false;
            Data::screenFramed();
        }

    }

    void Display::applyClip() {

        if (current == Screen::Framed) {
            gfx_setClip(OX, OY, Width, Height);
        }
        else {
            gfx_resetClip();
        }

    }

    void Display::clear() {

        applyClip();

        if (current == Screen::Framed) {
            gfx_fillRect(OX, OY, Width, Height, 0);
        }
        else {
            gfx_clear(0);
        }

    }

    void Display::endFrame() {

        if (current == Screen::Full || !borderShown) {
            gfx_flushAsync();
            borderShown = (current == Screen::Framed);
            if (borderShown) Data::openCache();         // the border has gone: its rows can hold pictures again
        }
        else {
            gfx_flushRectAsync(OX, OY, Width, Height);
        }

    }

    void Display::drawBitmap(int16_t x, int16_t y, uint16_t id, uint8_t, uint8_t flip, const uint8_t *remap) {

        if (id == 0) return;                            // the Pokitto's nullptr in a table
        Data::drawPicture(id, x + ox(), y + oy(), flip == FLIPH ? SPR_FLIP_H : 0, remap);

    }

    void Display::drawBackground(const Asset::Background &bg) {

        Data::drawBackground(bg.block, bg.rows, current == Screen::Framed ? OY : 0);

    }

}


// -----------------------------------------------------------------------------
//  Random numbers

static uint32_t rndState = 0x9E3779B9;

void rndSeed(uint32_t seed) {

    rndState = seed != 0 ? seed : 0x9E3779B9;

}

int32_t rnd(int32_t lo, int32_t hi) {

    if (lo >= hi) return lo;

    uint32_t x = rndState;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    rndState = x;

    return lo + (int32_t)(x % (uint32_t)(hi - lo));

}
