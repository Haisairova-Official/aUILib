/* Differential input for the three scalar ports. Emit bytes from every lane,
 * both scratch buffers, untouched stride padding, and the guard pixels.
 * The x86-64 release is the reference. The integer/geometry oracles in
 * tests/blur.c and tests/raster.c independently check the underlying math. */
#include "aui.h"
#include <assert.h>
#include <limits.h>
#include <stdio.h>

enum { W = 53, H = 31, STRIDE = 59, COUNT = STRIDE * H + 2 };
static uint32_t canvas[COUNT], layer[COUNT], scratch[COUNT];
static AuiSurface surface = {canvas + 1, W, H, STRIDE};
static uint32_t seed = 0x88d396feu;

static uint32_t next(void) {
    seed ^= seed << 13;
    seed ^= seed >> 17;
    seed ^= seed << 5;
    return seed;
}

static void reset(void) {
    for (int i = 0; i < COUNT; i++) {
        canvas[i] = next();
        layer[i] = next();
        scratch[i] = next();
    }
}

static void emit(const void *p, size_t n) {
    assert(fwrite(p, 1, n, stdout) == n);
}

static void rounds(void) {
    const int limits[] = {INT_MIN, -1, 0, 1, 2, 9, 21, 8192, INT_MAX};
    for (int i = 0; i < 512; i++) {
        reset();
        AuiRect r;
        r.x = (int)(next() % 67) - 31;
        r.y = (int)(next() % 47) - 20;
        r.w = (int)(next() % 103);
        r.h = (int)(next() % 63);
        if (i % 17 == 0)
            r = (AuiRect){-2378, -2383, 16384, 16384};
        uint32_t color = (next() & 0x00ffffffu) | ((uint32_t)i << 24);
        aui_round(&surface, &r, limits[i % 9], color);
        emit(canvas, sizeof canvas);
    }
}

static void bitmap(void) {
    uint32_t glyphs[256 * 11];
    char text[72];
    for (int i = 0; i < 256 * 11; i++) glyphs[i] = next();
    for (int i = 0; i < 71; i++) text[i] = (char)(next() % 255 + 1);
    text[71] = 0;
    for (int i = 0; i < 256; i++) {
        reset();
        AuiRect clip;
        clip.x = (int)(next() % 55) - 22;
        clip.y = (int)(next() % 37) - 9;
        clip.w = (int)(next() % 101);
        clip.h = (int)(next() % 43);
        AuiBitmapFont font = {glyphs, i % 32 + 1, i % 11 + 1, i % 71,
                              256 - (i % 67), i % 37 + 1, next()};
        if (i % 7 == 0) font.advance = INT_MAX;
        if (i % 23 == 0) font.width = 33;
        if (i % 41 == 0) font.count = 257;
        int visited = aui_bitmap_text(&surface, &clip, text, &font);
        emit(&visited, sizeof visited);
        emit(canvas, sizeof canvas);
    }
}

static void panels(void) {
    for (int i = 0; i < 160; i++) {
        reset();
        AuiRect rect;
        rect.x = (int)(next() % 8);
        rect.y = (int)(next() % 5);
        rect.w = 1 + (int)(next() % (W - rect.x));
        rect.h = 1 + (int)(next() % (H - rect.y));
        int ok = aui_glass(&surface, &rect, i % 23, (i % 71) - 2, next(), layer+1, scratch+1);
        assert(ok == 1);
        emit(canvas, sizeof canvas);
        emit(layer, sizeof layer);
        emit(scratch, sizeof scratch);
    }
}

static void motions(void) {
    AuiMotion m = {0};
    for (int i = 0; i < 20000; i++) {
        int target = i % 3 == 0 ? (int)(next() % 1400) - 200 : m.target;
        unsigned delta = i % 31 == 0 ? next() : next() % 255;
        unsigned duration = i % 19 == 0 ? UINT_MAX : next() % 1001;
        int active = aui_animate(&m, target, delta, duration);
        emit(&active, sizeof active);
        emit(&m, sizeof m);
    }
    for (int w = -1; w <= 257; w++) {
        reset();
        int n = 253 + (w & 7);
        aui_crossfade(canvas+1, layer+1, n, w);
        emit(canvas, sizeof canvas);
        /* Deliberately include negative channel deltas and random alpha. */
        aui_matte(scratch+1, layer+1, n);
        emit(scratch, sizeof scratch);
    }
}

int main(void) {
    rounds();
    bitmap();
    panels();
    motions();
    return ferror(stdout);
}
