#include "Game.h"
#include "images/Story.h"

#include "utils/Enums.h"


// -----------------------------------------------------------------------------
//  The story, on the whole screen.
//
//  The Pokitto wrote it on its 220 x 176 screen in the game's lettering; here
//  the same lettering is wrapped to 128 pixels (scripts/make_art.py, from
//  art/story/*.txt) and drawn from Story.cpp.
// -----------------------------------------------------------------------------

namespace Story {

    static constexpr uint8_t Space = 4;             // as the Pokitto's text spaced its words
    static constexpr int16_t Tallest = 16;          // the lettering's tallest glyph

    static int8_t glyph(uint8_t c) {

        switch (c) {
            case 'a' ... 'z':   return c - 'a';
            case ',':           return 26;
            case '.':           return 27;
            case ':':           return 28;
            case '-':           return 29;
            default:            return -1;
        }

    }

    // The time, as the Pokitto showed it: mm:ss and the word "minutes", centred.

    static void drawTime(int16_t y, uint32_t seconds) {

        uint8_t figures[5] = { (uint8_t)((seconds / 600) % 10), (uint8_t)((seconds / 60) % 10), 10,
                               (uint8_t)((seconds % 60) / 10), (uint8_t)(seconds % 10) };
        static const char word[] = "minutes";

        int16_t width = Space;
        for (uint8_t f : figures) width += Images::FigureSpacing[f];
        for (const char *c = word; *c; c++) width += Images::LetterSpacing[glyph(*c)];

        int16_t x = (128 - width) / 2;

        for (uint8_t f : figures) {
            sprite4(Images::Figures[f], x, y);
            x += Images::FigureSpacing[f];
        }

        x += Space;

        for (const char *c = word; *c; c++) {
            sprite4(Images::Letters[glyph(*c)], x, y + 2);
            x += Images::LetterSpacing[glyph(*c)];
        }

    }

    void draw(const uint8_t *text, int16_t y, uint32_t seconds) {

        while (*text != 0xFF) {

            int16_t x = text[0];
            y += text[1];
            text += 2;

            bool shown = y > -Tallest && y < 128;

            if (*text == '#') {
                if (shown) drawTime(y, seconds);
                while (*text) text++;
            }

            for (; *text; text++) {

                if (*text == ' ') {
                    x += Space;
                    continue;
                }

                int8_t g = glyph(*text);
                if (g < 0) continue;
                if (shown) sprite4(Images::Letters[g], x, y);
                x += Images::LetterSpacing[g];

            }

            text++;                                 // the line's 0

        }

    }

}


// The opening crawl: up the screen a pixel a frame, at 10 frames a second.

void Game::introText() {

    if (PC::buttons.pressed(BTN_A)) this->gameStateDetails.setCurrState(GAME_STATE_FOLLOW_SEQUENCE);

    this->introTextVariables.y = this->introTextVariables.y - 1;

    if (this->introTextVariables.y <= -Story::IntroHeight) {
        this->gameStateDetails.setCurrState(GAME_STATE_FOLLOW_SEQUENCE);
    }

    Story::draw(Story::Intro, this->introTextVariables.y);

}


// The ending. The Pokitto showed it as one page for 19 seconds, then how long
// the game took; on CHGame's smaller screen the page scrolls past, at 20 frames
// a second (about as long), then the time stays until A is pressed. A during
// the scroll skips to the time.

void Game::extroText() {

    if (this->stateCounter == 0) {

        if (PC::buttons.pressed(BTN_A)) {
            this->stateCounter = 1;
        }
        else {

            this->introTextVariables.y = this->introTextVariables.y - 1;

            if (this->introTextVariables.y <= -Story::EndingHeight) {
                this->stateCounter = 1;
            }
            else {
                Story::draw(Story::Ending, this->introTextVariables.y);
            }

        }

    }
    else {

        if (PC::buttons.pressed(BTN_A) && this->stateCounter > 10) {
            this->gameStateDetails.setCurrState(GAME_STATE_FOLLOW_SEQUENCE);
        }

        if (this->stateCounter < 255) this->stateCounter++;

    }

    if (this->stateCounter > 0) {
        Story::draw(Story::Time, (128 - Story::TimeHeight) / 2, (this->timeEnd - this->timeStart) / 1000);
    }

}
