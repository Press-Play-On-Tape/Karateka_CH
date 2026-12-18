#pragma once
// Host stand-ins for the parts of CHGame and CHGfx Karateka uses: enough to
// run it on a Mac and see its frames (run.sh). The drawing is host.cpp's.
#include <stdint.h>
#include <string.h>
#include <stdio.h>

#define A_BUTTON      (1u << 0)
#define B_BUTTON      (1u << 1)
#define UP_BUTTON     (1u << 2)
#define DOWN_BUTTON   (1u << 3)
#define LEFT_BUTTON   (1u << 4)
#define RIGHT_BUTTON  (1u << 5)
#define START_BUTTON  (1u << 6)
#define SELECT_BUTTON (1u << 7)

struct HostChGame {
    uint32_t frameCount = 0;
    uint8_t now = 0;
    uint8_t fps = 40;
    uint8_t buttons() const { return now; }
    void setFrameRate(uint8_t f) { fps = f; }
};
extern HostChGame chgame;

#define GFX_W 128
#define GFX_H 128
#define GFX_FB_STRIDE (GFX_W / 2)
extern uint8_t gfx_fb[GFX_FB_STRIDE * GFX_H];
void gfx_clear(uint8_t c);
void gfx_setClip(int x, int y, int w, int h);
void gfx_resetClip();
void gfx_pixel(int x, int y, uint8_t c);
void gfx_fillRect(int x, int y, int w, int h, uint8_t c);
void gfx_line(int x0, int y0, int x1, int y1, uint8_t c);
uint8_t *gfx_chunkScratch();
void gfx_flushRectAsync(int x, int y, int w, int h);
inline void gfx_flushAsync() { gfx_flushRectAsync(0, 0, GFX_W, GFX_H); }
inline void gfx_wait() {}
extern uint16_t gfx_panel[GFX_W * GFX_H];        // what the panel shows: only flushes change it

enum : uint8_t { SPR_FLIP_V = 1, SPR_FLIP_H = 2 };
void sprite4(const uint8_t *data, int x, int y, const uint8_t *remap = nullptr, int scale = 256, uint8_t flip = 0);
int text35(int x, int y, const char *s, uint8_t c);
int text35Width(const char *s);

namespace audio {
    struct Step { uint8_t hz, endHz, ms; };
    struct Effect { const Step *steps; uint8_t n, flags; };
    struct Melody { const uint8_t *notes; uint8_t count, unitMs, gapMs; };
    enum : uint8_t { SOFT = 0x10, GLIDE = 0x20 };
    extern int sfxCount, melodies, stops;
    inline void begin(const Effect *, uint8_t, bool = true) {}
    void sfx(uint8_t id);
    void melody(const Melody &m, bool = true);
    inline void stopMusic() { stops++; }
    inline void update() {}
}
#define AUDIO_STEP(hz, end, ms) { (uint8_t)(((hz) + 10) / 20), (uint8_t)(((end) + 10) / 20), (uint8_t)(((ms) + 1) / 2) }
#define AUDIO_REST(ms) { 0, 0, (uint8_t)(((ms) + 1) / 2) }
#define AUDIO_STEPS(name) static const audio::Step name[]
#define AUDIO_EFFECT(steps, flags) { steps, (uint8_t)(sizeof(steps) / sizeof((steps)[0])), (uint8_t)(flags) }

namespace pal {
    extern const uint16_t *current;
    inline void init(const uint16_t *p) { current = p; }
    inline void setCycling(bool) {}
    inline void commit() {}
}
