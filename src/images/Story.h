#pragma once

// The story's words, wrapped to the screen by scripts/make_art.py from
// art/story/*.txt (Story.cpp), and drawn in the game's own lettering.

#include <stdint.h>

namespace Story {

    // Each line: its x, the gap above it (pixels), its characters, 0. The end: 0xFF.
    extern const uint8_t Intro[];           // the opening crawl
    extern const uint8_t Ending[];          // after Mariko is saved
    extern const uint8_t Time[];            // ... and how long it took: a line of # is the time

    extern const int16_t IntroHeight;
    extern const int16_t EndingHeight;
    extern const int16_t TimeHeight;

    // The lines with the first's top at y (on the whole screen); a # line shows
    // the time, in seconds.
    void draw(const uint8_t *text, int16_t y, uint32_t seconds = 0);

}
