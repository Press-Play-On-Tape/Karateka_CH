// The host stand-ins' bodies: CHGfx's drawing (with its clip) into a 128 x 128
// 4 bpp framebuffer, CHGame's sprites and 3 x 5 font, and CHSd reading
// sdcard/KARATEKA.DAT.
#include <stdio.h>
#include <stdlib.h>
#include "CHGame.h"
#include "Fat.h"
#include "SdSpi.h"

HostChGame chgame;
uint8_t gfx_fb[GFX_FB_STRIDE * GFX_H];
int audio::sfxCount = 0, audio::melodies = 0, audio::stops = 0;
void audio::sfx(uint8_t id) { if (id > 8) { fprintf(stderr, "bad effect %d\n", id); abort(); } sfxCount++; }
void audio::melody(const Melody &m, bool) { if (!m.notes || !m.count) { fprintf(stderr, "empty melody\n"); abort(); } melodies++; }
const uint16_t *pal::current = nullptr;
uint32_t micros() { static uint32_t t = 12345; return t += 25013; }
uint32_t millis() { return micros() / 1000; }

static int cx0 = 0, cy0 = 0, cx1 = GFX_W, cy1 = GFX_H;
void gfx_setClip(int x, int y, int w, int h) { cx0 = x; cy0 = y; cx1 = x + w; cy1 = y + h; }
void gfx_resetClip() { gfx_setClip(0, 0, GFX_W, GFX_H); }

void gfx_pixel(int x, int y, uint8_t c) {
    if (c > 15) { fprintf(stderr, "bad colour %d\n", c); abort(); }
    if (x < cx0 || y < cy0 || x >= cx1 || y >= cy1) return;
    uint8_t &b = gfx_fb[y * GFX_FB_STRIDE + x / 2];
    b = (x & 1) ? (b & 0x0F) | (c << 4) : (b & 0xF0) | c;
}
void gfx_fillRect(int x, int y, int w, int h, uint8_t c);
void gfx_clear(uint8_t c) { gfx_fillRect(cx0, cy0, cx1 - cx0, cy1 - cy0, c); }     // as CHGfx's: inside the clip
void gfx_fillRect(int x, int y, int w, int h, uint8_t c) { for (int j = 0; j < h; j++) for (int i = 0; i < w; i++) gfx_pixel(x + i, y + j, c); }
void gfx_line(int x0, int y0, int x1, int y1, uint8_t c) {
    int dx = abs(x1 - x0), sx = x0 < x1 ? 1 : -1, dy = -abs(y1 - y0), sy = y0 < y1 ? 1 : -1, e = dx + dy;
    for (;;) {
        gfx_pixel(x0, y0, c);
        if (x0 == x1 && y0 == y1) break;
        int e2 = 2 * e;
        if (e2 >= dy) { e += dy; x0 += sx; }
        if (e2 <= dx) { e += dx; y0 += sy; }
    }
}
uint16_t gfx_panel[GFX_W * GFX_H];
void gfx_flushRectAsync(int x, int y, int w, int h) {
    for (int j = y; j < y + h; j++) for (int i = x; i < x + w; i++) {
        uint8_t b = gfx_fb[j * GFX_FB_STRIDE + i / 2];
        gfx_panel[j * GFX_W + i] = pal::current[(i & 1) ? b >> 4 : b & 15];
    }
}
static uint32_t scratch[256];
uint8_t *gfx_chunkScratch() { return (uint8_t *)scratch; }

void sprite4(const uint8_t *spr, int x, int y, const uint8_t *remap, int, uint8_t flip) {
    int w = spr[0], h = spr[1]; const uint8_t *p = spr + 2;
    for (int r = 0; r < h; r++) {
        int runs = *p++, col = 0;
        for (int k = 0; k < runs; k++) {
            uint8_t b = *p++; int len = (b >> 4) + 1, c = b & 15;
            if (c != 15) for (int i = 0; i < len; i++) {
                int xx = (flip & SPR_FLIP_H) ? x + w - 1 - (col + i) : x + col + i;
                int cc = remap ? remap[c] : c;
                if (cc == 15) { fprintf(stderr, "remapped to the clear colour\n"); abort(); }
                gfx_pixel(xx, y + r, cc);
            }
            col += len;
        }
        if (col > w) { fprintf(stderr, "sprite row %d is %d wide, not %d\n", r, col, w); abort(); }
    }
}

// CHGame's 3 x 5 font (Draw.cpp), lower case and all.
static const uint8_t F35[][3] = {
    {0x00,0x17,0x00},{0x03,0x00,0x03},{0x1F,0x0A,0x1F},{0x12,0x1F,0x09},{0x19,0x04,0x13},{0x0A,0x15,0x1A},{0x00,0x03,0x00},{0x00,0x0E,0x11},
    {0x11,0x0E,0x00},{0x0A,0x04,0x0A},{0x04,0x0E,0x04},{0x20,0x10,0x00},{0x04,0x04,0x04},{0x00,0x10,0x00},{0x18,0x06,0x01},{0x1F,0x11,0x1F},
    {0x12,0x1F,0x10},{0x1D,0x15,0x17},{0x11,0x15,0x1F},{0x07,0x04,0x1F},{0x17,0x15,0x1D},{0x1F,0x15,0x1D},{0x01,0x01,0x1F},{0x1F,0x15,0x1F},
    {0x17,0x15,0x1F},{0x0A,0x00,0x00},{0x20,0x1A,0x00},{0x04,0x0A,0x11},{0x0A,0x0A,0x0A},{0x11,0x0A,0x04},{0x02,0x29,0x06},{0x00,0x00,0x00},
    {0x1F,0x05,0x1F},{0x1F,0x15,0x1B},{0x1F,0x11,0x11},{0x1F,0x11,0x0E},{0x1F,0x15,0x11},{0x1F,0x05,0x01},{0x1F,0x11,0x1D},{0x1F,0x04,0x1F},
    {0x00,0x1F,0x00},{0x10,0x10,0x1F},{0x1F,0x04,0x1B},{0x1F,0x10,0x10},{0x1F,0x06,0x1F},{0x1F,0x01,0x1F},{0x1F,0x11,0x1F},{0x1F,0x05,0x07},
    {0x1F,0x31,0x1F},{0x1F,0x05,0x1B},{0x17,0x15,0x1D},{0x01,0x1F,0x01},{0x1F,0x10,0x1F},{0x0F,0x10,0x0F},{0x1F,0x0C,0x1F},{0x1B,0x04,0x1B},
    {0x07,0x1C,0x07},{0x19,0x15,0x13},{0x00,0x00,0x00},{0x00,0x00,0x00},{0x00,0x00,0x00},{0x00,0x00,0x00},{0x10,0x10,0x10},{0x00,0x00,0x00},
    {0x0C,0x12,0x1E},{0x1F,0x12,0x0C},{0x1E,0x12,0x12},{0x0C,0x12,0x1F},{0x0C,0x1A,0x14},{0x04,0x1F,0x05},{0x2E,0x2A,0x1E},{0x1F,0x02,0x1C},
    {0x00,0x1D,0x00},{0x20,0x1D,0x00},{0x1F,0x04,0x1A},{0x01,0x1F,0x00},{0x1E,0x04,0x1E},{0x1E,0x02,0x1E},{0x1E,0x12,0x1E},{0x3E,0x12,0x0C},
    {0x0C,0x12,0x3E},{0x1E,0x02,0x06},{0x14,0x12,0x0A},{0x02,0x0F,0x12},{0x1E,0x10,0x1E},{0x0E,0x10,0x0E},{0x1E,0x08,0x1E},{0x1A,0x04,0x1A},
    {0x2E,0x28,0x1E},{0x1A,0x12,0x16},
};
int text35(int x, int y, const char *s, uint8_t c) {
    int x0 = x;
    for (; *s; s++) {
        char ch = *s;
        if (ch == '\n') { x = x0; y += 7; continue; }
        if (ch == '~') { x += 2; continue; }
        if (ch >= '!' && ch <= 'z')
            for (int i = 0; i < 3; i++) for (int r = 0; r < 6; r++) if (F35[ch - '!'][i] >> r & 1) gfx_pixel(x + i, y + r, c);
        x += 4;
    }
    return x - x0;
}
const uint8_t *glyph35(char ch) { return ch >= '!' && ch <= 'z' ? F35[ch - '!'] : nullptr; }
int text35Width(const char *s) { int w = 0; for (; *s; s++) w += *s == '~' ? 2 : 4; return w ? w - 1 : 0; }

// The card: sdcard/<8.3 name>, read a block at a time. HOST_SD_BLOCKS counts the reads.
static FILE *card = nullptr;
long sdReads = 0;
bool sd::init() { return true; }
int8_t fat::mount(uint8_t *) { return OK; }
const char *hostCardRoot = "../../sdcard";
// A file in the top folder (dir.cluster 0) or in a folder of it (the folder's name in dir.cluster's place).
static char hostFolder[9];
static int8_t openOn(const char *sub, const char *name, fat::File &f) {
    char path[160], base[9] = {}, ext[4] = {};
    memcpy(base, name, 8); memcpy(ext, name + 8, 3);
    for (int i = 7; i >= 0 && base[i] == ' '; i--) base[i] = 0;
    snprintf(path, sizeof path, "%s/%s%s%s.%s", hostCardRoot, sub, *sub ? "/" : "", base, ext);
    if (card) fclose(card);
    card = fopen(path, "rb");
    if (!card) return fat::E_NOTFOUND;
    fseek(card, 0, SEEK_END); f.size = ftell(card); f.cluster = 2;
    return fat::OK;
}
int8_t fat::find(const char *name, File &f, uint8_t *) { return openOn("", name, f); }
int8_t fat::folder(const char *name, File &dir, uint8_t *) {
    memcpy(hostFolder, name, 8); for (int i = 7; i >= 0 && hostFolder[i] == ' '; i--) hostFolder[i] = 0;
    char path[160]; snprintf(path, sizeof path, "%s/%s", hostCardRoot, hostFolder);
    FILE *d = fopen(path, "r"); if (!d) return E_NOTFOUND; fclose(d);
    dir.cluster = 3; dir.size = 0; return OK;
}
int8_t fat::match(const File &dir, const char *pattern, uint8_t, File &f, char *, uint8_t *) { return openOn(dir.cluster == 3 ? hostFolder : "", pattern, f); }
int8_t fat::runs(const File &f, Run *out, uint8_t, uint8_t *) { out[0] = { 0, (f.size + 511) / 512 }; return 1; }
bool fat::read(const Run *run, uint32_t, uint32_t k, uint8_t *dst) {
    if (!card || k >= run[0].blocks) return false;
    memset(dst, 0, 512);
    fseek(card, k * 512, SEEK_SET); fread(dst, 1, 512, card);
    sdReads++;
    return true;
}

bool sd::stream(uint32_t lba, uint32_t n, uint8_t *buf0, uint8_t *buf1, BlockFn fn, void *ctx) {
    static fat::Run run;
    run = { 0, 0x7FFFFFFF };
    for (uint32_t k = 0; k < n; k++) {
        uint8_t *b = (k & 1) ? buf1 : buf0;
        if (!card) return false;
        memset(b, 0, 512);
        fseek(card, (lba + k) * 512, SEEK_SET);
        if (fread(b, 1, 512, card) == 0) return false;
        sdReads++;
        fn(b, ctx);
    }
    return true;
}
