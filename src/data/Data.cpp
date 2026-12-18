#include "Data.h"
#include "Assets.h"

#include <CHGame.h>
#include <CHGfx.h>
#include <Fat.h>
#include <SdSpi.h>
#include <string.h>

namespace Data {

    static fat::Run runs[4];
    static uint8_t nRuns = 0;
    static Status state = Status::NoCard;
    static int8_t why = 0;                                      // CHSd's error behind the state (fat::Err)
    static uint8_t frame = 0;

    #ifdef DATA_TRACE
    void trace(uint16_t b);                                     // scripts/host_test: the blocks read
    void traceStream(uint16_t n);
    #endif

    static inline uint16_t pad4(uint16_t n) { return (n + 3) & ~3; }


    // -------------------------------------------------------------------------
    //  The block buffer: two blocks in CHGfx's flush buffer, for this frame only.

    constexpr uint16_t NONE = 0xFFFF;
    constexpr uint16_t BLOCK = 512;
    static uint16_t blockTag[2] = { NONE, NONE };
    static uint8_t blockNext = 0;                               // the slot the next read goes in

    void newFrame() {

        blockTag[0] = blockTag[1] = NONE;
        frame++;

    }

    static bool readBlock(uint16_t b, uint8_t *dst) {

        if (fat::read(runs, nRuns, b, dst)) return true;

        // The card may have been knocked: start it again and try once more.

        return sd::init() && fat::read(runs, nRuns, b, dst);

    }

    __attribute__((noinline)) static const uint8_t *block(uint16_t b) {

        uint8_t *buf = gfx_chunkScratch();

        if (blockTag[0] == b) return buf;
        if (blockTag[1] == b) return buf + BLOCK;

        #ifdef DATA_TRACE
        trace(b);
        #endif

        uint8_t slot = blockNext;
        uint8_t *dst = buf + slot * BLOCK;
        blockNext = slot ^ 1;

        if (state != Status::OK || !readBlock(b, dst)) {
            if (state == Status::OK) state = Status::ReadError;
            memset(dst, 0, BLOCK);
            blockTag[slot] = NONE;
            return dst;
        }

        blockTag[slot] = b;
        return dst;

    }


    // -------------------------------------------------------------------------
    //  The picture cache, in three arenas: the framebuffer's rows the panel is
    //  not sent (0 - 19: arena 0, and 108 - 127: arena 1) and some RAM (2).
    //
    //  A new picture goes where the pictures it pushes out were drawn longest
    //  ago (best: none), never over one drawn in this frame.

    constexpr uint8_t ARENAS = 3;
#ifndef RAM_ARENA_SIZE
#define RAM_ARENA_SIZE 1024                                     // what RAM is left (scripts/build.sh reports it)
#endif
    constexpr uint16_t BORDER_ARENA = 20 * GFX_FB_STRIDE;
    constexpr uint8_t ENTRIES = 40;
    constexpr uint8_t BORDER = 0b011;                           // the arenas in the border's rows

    static uint32_t ramArena[RAM_ARENA_SIZE / 4];
    static const uint16_t arenaSize[ARENAS] = { BORDER_ARENA, BORDER_ARENA, RAM_ARENA_SIZE };

    static uint16_t entryId[ENTRIES];                           // 0 = empty
    static uint16_t entryOff[ENTRIES];
    static uint16_t entryLen[ENTRIES];
    static uint8_t entryArena[ENTRIES];
    static uint8_t entryFrame[ENTRIES];                         // the frame it was last drawn in

    static uint8_t closed = BORDER;                             // arenas not to use (a bit each)

    static void drop(uint8_t arenas) {

        for (uint8_t i = 0; i < ENTRIES; i++) {
            if (arenas & (1 << entryArena[i])) entryId[i] = 0;
        }

    }

    void screenFull() {

        drop(BORDER);
        closed = BORDER;

    }

    void screenFramed() {

        drop(BORDER);                                           // cleared to black
        closed = BORDER;                                        // and shown once (openCache())

    }

    void openCache() {

        closed = 0;

    }

    static uint8_t *arena(uint8_t a) {

        switch (a) {
            case 0:     return gfx_fb;
            case 1:     return gfx_fb + 108 * GFX_FB_STRIDE;
            default:    return (uint8_t *)ramArena;
        }

    }

    // How long ago the most recently drawn picture in [at, at + len) of arena
    // a was drawn: 255 if there is none, 0 if it was drawn in this frame.

    static uint8_t ageOf(uint8_t a, uint16_t at, uint16_t len) {

        uint8_t age = 255;

        for (uint8_t i = 0; i < ENTRIES; i++) {

            if (entryId[i] && entryArena[i] == a && entryOff[i] < at + len && at < entryOff[i] + entryLen[i]) {
                uint8_t ago = frame - entryFrame[i];
                if (ago < age) age = ago;
            }

        }

        return age;

    }

    // Room for len bytes for entry e, or nullptr. The places tried: the start
    // of each arena and the end of each picture.

    static uint8_t *allocate(uint16_t len, uint8_t e) {

        uint8_t bestArena = 0;
        uint16_t bestAt = 0;
        uint8_t bestAge = 0;

        for (uint8_t a = 0; a < ARENAS; a++) {

            if (closed & (1 << a)) continue;

            for (uint8_t i = 0; i <= ENTRIES; i++) {

                uint16_t at = 0;

                if (i < ENTRIES) {
                    if (!entryId[i] || entryArena[i] != a) continue;
                    at = entryOff[i] + entryLen[i];
                }

                if (at + len > arenaSize[a]) continue;

                uint8_t age = ageOf(a, at, len);

                if (age > bestAge) {
                    bestAge = age;
                    bestArena = a;
                    bestAt = at;
                }

            }

        }

        if (bestAge == 0) return nullptr;

        for (uint8_t i = 0; i < ENTRIES; i++) {
            if (entryId[i] && entryArena[i] == bestArena && entryOff[i] < bestAt + len && bestAt < entryOff[i] + entryLen[i]) {
                entryId[i] = 0;
            }
        }

        entryArena[e] = bestArena;
        entryOff[e] = bestAt;
        entryLen[e] = len;
        return arena(bestArena) + bestAt;

    }


    // -------------------------------------------------------------------------
    //  Pictures: a header (strips, 0, length in the cache) and strips (first
    //  row, 0, length, then a span sprite), as scripts/make_art.py writes them.

    static void drawStrips(const uint8_t *p, int16_t x, int16_t y, uint8_t flip, const uint8_t *remap) {

        uint8_t n = p[0];
        p += 4;

        for (uint8_t i = 0; i < n; i++) {
            uint16_t len = p[2] | (p[3] << 8);
            sprite4(p + 4, x, y + p[0], remap, 256, flip);
            p += 4 + pad4(len);
        }

    }

    // The next strip of a picture read from the card, from (blk, off): a
    // strip that would have crossed a block is at the start of the next.

    static const uint8_t *nextStrip(uint16_t &blk, uint16_t &off) {

        if (off >= BLOCK) { blk++; off = 0; }
        const uint8_t *s = block(blk) + off;

        if (s[2] == 0 && s[3] == 0) {
            blk++;
            off = 0;
            s = block(blk);
        }

        off += 4 + pad4(s[2] | (s[3] << 8));
        return s;

    }

    __attribute__((noinline)) void drawPicture(uint16_t id, int16_t x, int16_t y, uint8_t flip, const uint8_t *remap) {

        if (state != Status::OK) return;

        // In the cache? If not, an empty entry for it, or the least recently drawn.

        uint8_t e = 0;
        uint8_t oldest = 0;
        bool empty = false;

        for (uint8_t i = 0; i < ENTRIES; i++) {

            if (entryId[i] == id) {
                entryFrame[i] = frame;
                drawStrips(arena(entryArena[i]) + entryOff[i], x, y, flip, remap);
                return;
            }

            if (empty) continue;

            if (entryId[i] == 0) {
                e = i;
                empty = true;
            }
            else if ((uint8_t)(frame - entryFrame[i]) >= oldest) {
                oldest = frame - entryFrame[i];
                e = i;
            }

        }

        uint16_t blk = id >> 7;
        uint16_t off = (id & 127) << 2;
        const uint8_t *p = block(blk) + off;
        const uint8_t n = p[0];
        const uint16_t len = p[2] | (p[3] << 8);
        off += 4;

        // Room in the cache? Then the whole picture goes there, and is drawn from there.

        uint8_t *dst = nullptr;

        if (empty || oldest != 0) {
            entryId[e] = 0;
            dst = allocate((len + 3) & ~3, e);
        }

        if (dst != nullptr) {

            dst[0] = n;
            dst[1] = 0;
            dst[2] = len & 0xFF;
            dst[3] = len >> 8;

            uint16_t at = 4;

            for (uint8_t i = 0; i < n; i++) {
                const uint8_t *s = nextStrip(blk, off);
                uint16_t sl = s[2] | (s[3] << 8);
                if (at + 4 + sl > len) break;                   // a broken file: not past the room
                memcpy(dst + at, s, 4 + sl);
                at += 4 + pad4(sl);
            }

            if (state != Status::OK) return;

            entryId[e] = id;
            entryFrame[e] = frame;
            drawStrips(dst, x, y, flip, remap);
            return;

        }

        // No room: strip by strip, straight from the blocks.

        for (uint8_t i = 0; i < n; i++) {
            const uint8_t *s = nextStrip(blk, off);
            sprite4(s + 4, x, y + s[0], remap, 256, flip);
        }

    }


    // -------------------------------------------------------------------------
    //  Backgrounds: whole rows of the framebuffer, streamed into it.

    struct Into {
        uint8_t *dst;
        uint16_t left;
    };

    static void intoFrame(const uint8_t *block, void *ctx) {

        Into *in = (Into *)ctx;
        uint16_t n = in->left < BLOCK ? in->left : BLOCK;
        memcpy(in->dst, block, n);
        in->dst += n;
        in->left -= n;

    }

    // The card's block for the file's block k (0 if it is past the end), and
    // how many follow it in the same run.

    static uint32_t lbaOf(uint32_t k, uint32_t &inRun) {

        for (uint8_t r = 0; r < nRuns; r++) {
            if (k < runs[r].blocks) {
                inRun = runs[r].blocks - k;
                return runs[r].lba + k;
            }
            k -= runs[r].blocks;
        }

        inRun = 0;
        return 0;

    }

    void drawBackground(uint16_t first, uint8_t rows, int16_t row) {

        if (state != Status::OK) return;

        uint16_t bytes = rows * GFX_FB_STRIDE;
        uint16_t blocks = (bytes + BLOCK - 1) / BLOCK;
        uint8_t *buf = gfx_chunkScratch();

        Into in = { gfx_fb + row * GFX_FB_STRIDE, bytes };
        uint16_t k = 0;

        // One multi-block read for each of the file's runs the picture is in,
        // the blocks arriving by DMA while the last is copied.

        while (k < blocks) {

            uint32_t inRun;
            uint32_t lba = lbaOf(first + k, inRun);
            if (inRun == 0) break;

            uint16_t n = blocks - k < inRun ? blocks - k : inRun;

            #ifdef DATA_TRACE
            traceStream(n);
            #endif

            if (!sd::stream(lba, n, buf, buf + BLOCK, intoFrame, &in)) break;
            k += n;

        }

        blockTag[0] = blockTag[1] = NONE;                       // the stream used the block buffer

        if (k == blocks) return;

        // The stream failed: start the card again, then a block at a time.

        sd::init();
        in.dst = gfx_fb + row * GFX_FB_STRIDE;
        in.left = bytes;

        for (k = 0; k < blocks; k++) {
            intoFrame(block(first + k), &in);
        }

    }


    // -------------------------------------------------------------------------

    Status begin() {

        memset(entryId, 0, sizeof(entryId));
        blockTag[0] = blockTag[1] = NONE;

        uint8_t *buf = gfx_chunkScratch();

        why = sd::init() ? fat::mount(buf) : fat::E_READ;

        if (why != fat::OK) {
            state = Status::NoCard;
            return state;
        }


        // In the top folder; or, if the game's sdcard folder was copied whole, in that.

        fat::File dir, f;
        int8_t n = fat::find("KARATEKADAT", f, buf);

        if (n == fat::E_NOTFOUND && fat::folder("SDCARD     ", dir, buf) == fat::OK) {
            n = fat::match(dir, "KARATEKADAT", 0, f, nullptr, buf);
        }

        if (n == fat::OK) n = fat::runs(f, runs, 4, buf);

        if (n <= 0) {
            why = (n == 0 ? fat::E_CHAIN : n);                  // (0 runs: an empty file)
            nRuns = 0;
            state = Status::NoFile;
            return state;
        }

        nRuns = n;

        // Block 0: "KRTK", then the signature scripts/make_art.py gave this build.

        if (!fat::read(runs, nRuns, 0, buf)) {
            state = Status::ReadError;
            return state;
        }

        uint32_t sig;
        memcpy(&sig, buf + 4, 4);

        // WrongFile's detail: 1 if block 0 isn't this game's at all (so the card's
        // reads are wrong), 2 if it is but from another build of the game.

        why = memcmp(buf, "KRTK", 4) != 0 ? 1 : (sig != Asset::Signature ? 2 : 0);
        state = why ? Status::WrongFile : Status::OK;
        return state;

    }

    Status status() {

        return state;

    }

    int8_t detail() {

        return why;

    }

}
