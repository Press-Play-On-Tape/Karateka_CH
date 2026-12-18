#pragma once

// -----------------------------------------------------------------------------
//  The parts of the Pokitto library Karateka used, rebuilt on CHGame's.
//
//  The Pokitto drew Karateka on a 110 x 88 screen. CHGame's is 128 x 128, so
//  the game keeps its own coordinates and is drawn at (OX, OY): centred, with
//  a black border, clipped to its 110 x 88 as the Pokitto's screen clipped it.
//  Only that part of the framebuffer is sent to the panel: the rows above and
//  below it hold the picture cache (src/data/Data.cpp).
//
//  The splash and the story (Screen::Full) use the whole screen, in its own
//  coordinates.
//
//  Pictures are IDs (src/data/Assets.h): drawBitmap() finds the picture in the
//  SD card's file, through the cache. The few pictures kept in flash
//  (src/images/Sprites.h) are drawn with drawSprite().
// -----------------------------------------------------------------------------

#include <Arduino.h>
#include <CHGame.h>
#include "../data/Assets.h"

#define BTN_LEFT    0
#define BTN_UP      1
#define BTN_RIGHT   2
#define BTN_DOWN    3
#define BTN_A       4
#define BTN_B       5
#define BTN_C       6               // the Pokitto's C: SELECT or START here
#define NUM_BTN     7

// drawBitmap()'s rotation and flip, as the Pokitto named them.
#define NOROT       0
#define NOFLIP      0
#define FLIPH       1

namespace CHGamePlatform {

    // The Pokitto's buttons: a count of the frames each has been held
    // (0 = up, 1 = went down this poll, 0xFFFF = came up this poll).
    class Buttons {

        public:

            void pollButtons();

            bool pressed(uint8_t b) const                   { return states[b] == 1; }
            bool released(uint8_t b) const                  { return states[b] == 0xFFFF; }
            bool repeat(uint8_t b, uint16_t period) const {
                if (states[b] == 0xFFFF || states[b] == 0) return false;
                return period <= 1 ? true : (states[b] % period) == 1;
            }

        private:

            uint16_t states[NUM_BTN] = {};

    };

    struct Core {

        static Buttons buttons;
        static uint32_t &frameCount;

        static void setFrameRate(uint8_t fps)               { chgame.setFrameRate(fps); }
        static uint32_t getTime()                           { return millis(); }

    };

    enum class Screen : uint8_t {
        Framed,             // the Pokitto's 110 x 88, in the middle
        Full,               // the whole 128 x 128 (the splash, the story)
    };

    class Display {

        public:

            // The Pokitto's screen, and where it is on CHGame's.
            static constexpr int16_t Width = 110;
            static constexpr int16_t Height = 88;
            static constexpr int16_t OX = 9;
            static constexpr int16_t OY = 20;

            // Which screen the frame is drawn on; the clip and what is sent follow.
            static void setScreen(Screen s);
            static Screen screen()                          { return current; }
            static void applyClip();                        // the screen's clip, for the frame's drawing

            static void endFrame();                         // after the frame: send it to the panel

            // The frame (or, on the full screen, all of it) in black, as the Pokitto's clear().
            static void clear();

            // A picture on the SD card (src/data/Assets.h; 0 draws nothing), in
            // the game's coordinates; mirrored (FLIPH) and recoloured (16 colours) if asked.
            static void drawBitmap(int16_t x, int16_t y, uint16_t id, uint8_t rotation = NOROT, uint8_t flip = NOFLIP,
                                   const uint8_t *remap = nullptr);

            // A picture in flash (src/images/Sprites.h), in the game's coordinates.
            static void drawSprite(int16_t x, int16_t y, const uint8_t *sprite)  { sprite4(sprite, x + ox(), y + oy()); }

            // A background (src/data/Assets.h): whole rows, from the card.
            static void drawBackground(const Asset::Background &bg);

            // A line, both ends drawn, as the Pokitto drew them.
            static void drawLine(int16_t x0, int16_t y0, int16_t x1, int16_t y1, uint8_t c) {
                gfx_line(x0 + ox(), y0 + oy(), x1 + ox(), y1 + oy(), c);
            }

            // Text in CHGame's 3 x 5 font (the Pokitto printed in its fontTight).
            static void print(int16_t x, int16_t y, const char *s, uint8_t c) { text35(x + ox(), y + oy(), s, c); }

        private:

            static int16_t ox()                             { return current == Screen::Framed ? OX : 0; }
            static int16_t oy()                             { return current == Screen::Framed ? OY : 0; }

            static Screen current;
            static bool borderShown;                        // the panel's border is black

    };

}

// The game's random numbers, as the Pokitto's random() gave them (an
// xorshift: newlib's rand() costs flash).
void rndSeed(uint32_t seed);
int32_t rnd(int32_t lo, int32_t hi);            // lo .. hi - 1

using PC = CHGamePlatform::Core;
using PD = CHGamePlatform::Display;
