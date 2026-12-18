#pragma once

// -----------------------------------------------------------------------------
//  The SD card's KARATEKA.DAT: Karateka's pictures.
//
//  They are far too many for CHGame's flash, so scripts/make_art.py packs them
//  into one file of 512-byte blocks, and an ID (src/data/Assets.h) says where
//  each is: block << 7 | offset / 4. A picture is in strips (span sprites of a
//  few rows each), and a strip is never split between blocks.
//
//  Reading a block from the card takes 1 - 1.5 ms, so a frame can only afford
//  a few. Two caches keep it to that:
//
//  - Pictures: a picture, once read, is kept whole in the framebuffer's rows
//    that are never sent to the panel (above and below the game's 110 x 88)
//    and in a little RAM, until the room is needed for another. A picture
//    drawn in this frame is never pushed out, so a screen with more pictures
//    than fit misses on a few each frame instead of on all of them.
//  - Blocks: the last two blocks read, in CHGfx's flush buffer (free while the
//    game draws). They hold the pictures that did not fit.
//
//  The backgrounds (whole rows of the screen) are streamed from the card into
//  the framebuffer each frame they are drawn: about 2 ms for a full one.
//
//  The card shares the panel's SPI bus, so it can only be read between
//  gfx_wait() and the next flush: the game only draws there (Karateka_CH.ino).
// -----------------------------------------------------------------------------

#include <stdint.h>

namespace Data {

    enum class Status : uint8_t {
        OK,
        NoCard,         // no card, or not one CHSd can read (FAT16 / FAT32)
        NoFile,         // no KARATEKA.DAT in its top folder or in SDCARD/ (or in too many pieces)
        WrongFile,      // a KARATEKA.DAT from another build of the game
        ReadError,      // the card stopped answering
    };

    // Finds the file and checks it is this build's; empties the caches. Call
    // it after gfx_wait().
    Status begin();

    // What went wrong last (OK if nothing).
    Status status();
    int8_t detail();    // the SD library's error behind it (fat::Err in CHSd's Fat.h), for the problem screen

    // Each frame, after gfx_wait(): the flush has been using the block buffer.
    void newFrame();

    // The screen's layout, for the picture cache: screenFull() when the whole
    // screen is about to be shown (its border rows can't hold pictures),
    // screenFramed() when the screen goes back to the Pokitto's 110 x 88 (the
    // border is cleared, and sent once), and openCache() once it has been sent.
    void screenFull();
    void screenFramed();
    void openCache();

    // A picture (an ID from Assets.h) at a place on the screen, mirrored
    // (SPR_FLIP_H) and recoloured (16 colours) if asked.
    void drawPicture(uint16_t id, int16_t x, int16_t y, uint8_t flip, const uint8_t *remap);

    // A background: rows from block `block` of the file, into the framebuffer
    // from row `row`.
    void drawBackground(uint16_t block, uint8_t rows, int16_t row);

}
