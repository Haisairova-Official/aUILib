/* Standalone integer oracle. Build alongside src/blur.S, without a UI host. */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void aui_blur(uint32_t *, uint32_t *, int, int, int);

static uint32_t seed = 0x85f137;
static uint32_t next_pixel(void) {
    seed ^= seed << 13;
    seed ^= seed >> 17;
    seed ^= seed << 5;
    return seed;
}

static void reference(uint32_t *dst, const uint32_t *src, int w, int h,
                      int r, int vertical) {
    const int limit = (vertical ? h : w) - 1;
    for (int y = 0; y < h; ++y) {
        for (int x = 0; x < w; ++x) {
            unsigned sums[4] = {0}, pixel = 0;
            for (int i = -r; i <= r; ++i) {
                int p = (vertical ? y : x) + i;
                p = p < 0 ? 0 : (p > limit ? limit : p);
                uint32_t value = src[vertical ? p*w + x : y*w + p];
                for (int c = 0; c < 4; ++c) sums[c] += (value >> (8*c)) & 255u;
            }
            for (int c = 0; c < 4; ++c)
                pixel |= (sums[c] / (2*r + 1)) << (8*c);
            dst[y*w + x] = pixel;
        }
    }
}

static int check(int w, int h, int radius, int solid) {
    int n = w*h, r = radius > 64 ? 64 : radius;
    uint32_t *blocks = calloc((size_t)(n+2)*4, sizeof(uint32_t));
    if (!blocks) return 1;
    uint32_t *src = blocks+1, *tmp = src+n+2, *expected = tmp+n+2;
    uint32_t *mid = expected+n+2;
    src[-1] = src[n] = tmp[-1] = tmp[n] = 0xdecaface;
    for (int i = 0; i < n; ++i) src[i] = solid ? UINT32_MAX : next_pixel();
    if (r > 0) {
        reference(mid, src, w, h, r, 0);
        reference(expected, mid, w, h, r, 1);
    } else {
        memcpy(expected, src, (size_t)n*sizeof(*src));
    }
    aui_blur(src, tmp, w, h, radius);
    int fail = src[-1] != 0xdecaface || src[n] != 0xdecaface ||
               tmp[-1] != 0xdecaface || tmp[n] != 0xdecaface;
    if (fail) fprintf(stderr, "Buffer guard changed (%dx%d, r=%d)\n", w,h,radius);
    for (int i = 0; i < n; ++i) {
        if (src[i] != expected[i] || tmp[i] != mid[i]) {
            fprintf(stderr, "%dx%d, r=%d, index %d: %08x/%08x expected %08x/%08x\n",
                    w, h, radius, i, (unsigned)src[i], (unsigned)tmp[i],
                    (unsigned)expected[i], (unsigned)mid[i]);
            fail = 1;
            break;
        }
    }
    free(blocks);
    return fail;
}

int main(void) {
    uint32_t src = 1, tmp = 2;
    aui_blur(NULL, &tmp, 1, 1, 1);
    aui_blur(&src, NULL, 1, 1, 1);
    aui_blur(&src, &tmp, 1, 0, 1);
    aui_blur(&src, &tmp, -1, 1, 1);
    aui_blur(&src, &tmp, 16385, 1, 1);
    if (src != 1 || tmp != 2) return 1;

    for (int r = -1; r <= 65; ++r) {
        if (check(1,1,r,0) || check(1,7,r,0) || check(4,1,r,0) ||
            check(17,13,r,0) || check(7,3,r,1) ||
            check(2*r+5,6,r,0) || check(3,2*r+3,r,0)) return 1;
    }
    if (check(16384,1,9,0) || check(1,16384,2,0) ||
        check(129,133,64,0) || check(108,79,5000,0)) return 1;
    puts("aui_blur: both passes match the integer reference (473 cases)");
    return 0;
}
