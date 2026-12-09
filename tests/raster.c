/* Compare every visible and padded pixel with a scalar circle-distance
 * reference. Guard rows exercise clipping on all four sides. */
#include "aui.h"
#include <math.h>
#include <stdio.h>
#include <stdint.h>

enum { W = 43, H = 35, PITCH = W + 8, COUNT = PITCH * (H + 2) };
static uint32_t got[COUNT], original[COUNT];
static uint32_t seed = 0x982a13cb;

static uint32_t random_word(void) {
    seed = seed * 1664525u + 1013904223u;
    return seed;
}

static int min_i(int a, int b) { return a < b ? a : b; }

static uint32_t reference(uint32_t dst, uint32_t color, int radius,
                          AuiRect rect, int x, int y) {
    if (x < 0 || y < 0 || x >= W || y >= H) return dst;
    x -= rect.x;
    y -= rect.y;
    if (x < 0 || y < 0 || x >= rect.w || y >= rect.h) return dst;
    int r = min_i(radius, min_i(rect.w, rect.h) / 2);
    unsigned alpha = color >> 24;
    if (r > 0) {
        double dx = r - 0.5 - min_i(x, rect.w - 1 - x);
        double dy = r - 0.5 - min_i(y, rect.h - 1 - y);
        if (dx < 0) dx = 0;
        if (dy < 0) dy = 0;
        double coverage = r + 0.5 - sqrt(dx * dx + dy * dy);
        if (coverage <= 0) return dst;
        if (coverage < 1) alpha = (unsigned)(alpha * coverage + 0.5);
    }
    uint32_t out = 0xff000000u;
    for (int channel = 0; channel < 24; channel += 8) {
        unsigned src = (color >> channel) & 255;
        unsigned back = (dst >> channel) & 255;
        out |= ((src * alpha + back * (255 - alpha) + 127) / 255) << channel;
    }
    return out;
}

static int check(AuiRect rect, int radius, uint32_t color) {
    AuiSurface s = { got + PITCH, W, H, PITCH };
    for (int i = 0; i < COUNT; ++i)
        got[i] = original[i] = random_word() | 0xff000000u;
    aui_round(&s, &rect, radius, color);
    for (int i = 0; i < COUNT; ++i) {
        int x = i % PITCH, y = i / PITCH - 1;
        uint32_t want = reference(original[i], color, radius, rect, x, y);
        if (got[i] == want) continue;
        fprintf(stderr, "rect (%d,%d %dx%d) r=%d argb=%08x at %d,%d: %08x != %08x\n",
                rect.x, rect.y, rect.w, rect.h, radius, (unsigned)color, x, y,
                (unsigned)got[i], (unsigned)want);
        return 0;
    }
    return 1;
}

int main(void) {
    static const uint32_t colors[] = {
        0x00000000u, 0x0100ff7fu, 0x7f4df9e3u, 0x803773d8u,
        0xfeff0000u, 0xff449922u, 0xffffffffu
    };
    static const AuiRect rects[] = {
        { 0, 0, W, H }, { -12, -7, 57, 49 }, { 3, 4, 1, 1 }, { 0, 5, 2, 2 },
        { -2, 0, 4, 4 }, { 4, 5, 25, 25 }, { 1, 1, 26, 26 },
        { W-1, H-1, 4, 1 }, { W, H, 9, 9 }, { -18, -18, 18, 18 },
        { -16384, 0, 16384, 1 }, { 0, -8, 0, 12 }, { 0, 0, 12, -1 }
    };
    for (unsigned i = 0; i < sizeof rects / sizeof *rects; ++i)
        for (unsigned j = 0; j < sizeof colors / sizeof *colors; ++j)
            for (int r = -1; r <= 25; r += 2)
                if (!check(rects[i], r, colors[j])) return 1;

    if (!check((AuiRect){ -10, 3, 48, 13 }, 0, 0x80224abbu)) return 1;
    if (!check((AuiRect){ -2378, -2383, 16384, 16384 }, 8192, 0xff7755aau)) return 1;
    for (int i = 0; i < 2000; ++i) {
        int x = (int)(random_word() % (W * 2)) - W;
        int y = (int)(random_word() % (H * 2)) - H;
        int w = (int)(random_word() % (W * 2));
        int h = (int)(random_word() % (H * 2));
        int r = (int)(random_word() % 64);
        if (!check((AuiRect){ x, y, w, h }, r, random_word())) return 1;
    }
    AuiSurface bad = { got + PITCH, W, H, W - 1 };
    aui_round(NULL, rects, 4, 0xffffffffu);
    aui_round(&bad, NULL, 4, 0xffffffffu);
    for (int i = 0; i < COUNT; ++i) got[i] = original[i];
    aui_round(&bad, rects, 4, 0xffffffffu);
    for (int i = 0; i < COUNT; ++i) if (got[i] != original[i]) return 1;
    puts("raster: clipping, antialiasing, opacity and guard pixels passed");
    return 0;
}
