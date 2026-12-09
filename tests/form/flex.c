/* Reference greedy ranges + independent per-line allocation. */
#include "aui_flex.h"
#include <assert.h>
#include <inttypes.h>
#include <limits.h>
#include <stdio.h>
#include <string.h>

_Static_assert(sizeof(AuiFlexItem) == 48 && sizeof(AuiFlex) == 32, "flex ABI");
static uint32_t seed = 17;
static uint32_t random_n(uint32_t n) {
    seed = seed * 1664525u + 1013904223u;
    return (seed >> 8) % n;
}

static int reference(AuiFlex b, AuiFlexItem *v, int n) {
    int main = b.vertical ? b.bounds.h : b.bounds.w;
    int cross = b.vertical ? b.bounds.w : b.bounds.h;
    int used = 0, lines = 0;
    for (int start = 0; start < n;) {
        int end = start, demand = 0, minimum = 0, grow = 0, high = 0;
        while (end < n) {
            AuiFlexItem t = v[end];
            int outer = (end > start ? b.gap : 0) + t.margin_start + t.margin_end;
            if (b.wrap && end > start && demand + outer + t.natural > main) break;
            demand += outer + t.natural;
            minimum += outer + t.minimum;
            grow += t.grow;
            int h = t.cross + t.margin_before + t.margin_after;
            if (h > high) high = h;
            ++end;
        }
        if (minimum > main || used + high > cross) return 0;
        int cursor = 0;
        int total = demand > main ? demand - minimum : grow;
        int spare = demand > main ? main - minimum : main - demand;
        for (int i = start; i < end; ++i) {
            AuiFlexItem t = v[i];
            int w = demand > main ? t.natural - t.minimum : t.grow;
            int extra = total ? spare * w / total : 0;
            int size = (demand > main ? t.minimum : t.natural) + extra;
            spare -= extra;
            total -= w;
            cursor += t.margin_start;
            int side = used + t.margin_before;
            v[i].rect = b.vertical ?
                (AuiRect){b.bounds.x + side, b.bounds.y + cursor, t.cross, size} :
                (AuiRect){b.bounds.x + cursor, b.bounds.y + side, size, t.cross};
            cursor += size + t.margin_end + b.gap;
        }
        start = end;
        used += high + b.line_gap;
        ++lines;
    }
    return lines;
}

static int scale(int px, int dpi) { return (px * dpi + 48) / 96; }

int main(void) {
    AuiFlex box = {{0,0,300,120}, 6, 8, 0, 1};
    AuiFlexItem v[24] = {0}, expected[24], original[24];
    assert(!aui_flex(NULL, v, 1) && !aui_flex(&box, NULL, 1));
    assert(!aui_flex(&box, v, 0) && !aui_flex(&box, v, 16385));
    /* Measured advances supplied by the host. Fixed 16 px ideographs for
     * this test font, with a long label and a shorter picker button. */
    const char *label = "选择解压后的图形资源和动画文件输出目录";
    const int dpis[] = {96,120,168,192};
    for (int i = 0; i < 4; ++i) {
        int dpi = dpis[i], m = scale(4, dpi), row = scale(22, dpi);
        int natural = scale((int)strlen(label) / 3 * 16, dpi);
        box = (AuiFlex){{-5,7,scale(144,dpi),scale(96,dpi)},m,2*m,0,1};
        v[0] = (AuiFlexItem){scale(48,dpi),natural,1,row,m,m,m,m,{0}};
        v[1] = (AuiFlexItem){scale(64,dpi),scale(80,dpi),0,row,m,m,m,m,{0}};
        assert(aui_flex(&box, v, 2) == 2);
        assert(v[0].rect.x == -5 + m && v[0].rect.w == box.bounds.w - 2*m);
        assert(v[1].rect.y == 7 + row + 5*m);
        box.wrap = 0;
        assert(aui_flex(&box, v, 2) == 1);
        assert(v[1].rect.x + v[1].rect.w + m == box.bounds.x + box.bounds.w);
        box.bounds.w = scale(512,dpi);
        assert(aui_flex(&box, v, 2) == 1);
        assert(v[0].rect.w > natural && v[1].rect.w == v[1].natural);
    }
    box = (AuiFlex){{0,0,16384,16384},0,0,0,0};
    v[0] = (AuiFlexItem){0,0,16384,16384,0,0,0,0,{0}};
    v[1] = v[0];
    assert(aui_flex(&box, v, 2) == 1 && v[0].rect.w == 8192 && v[1].rect.w == 8192);
    v[1].margin_after = -1;
    assert(!aui_flex(&box, v, 2));
    v[1].margin_after = 0;
    v[1].minimum = 1;
    assert(!aui_flex(&box, v, 2));
    v[1].minimum = 0;
    box.bounds.x = INT_MIN;
    assert(!aui_flex(&box, v, 2));
    box.bounds.x = 1;
    box.vertical = 2;
    assert(!aui_flex(&box, v, 2));
    uint32_t hash = 0;
    int success = 0;
    for (int k = 0; k < 12000; ++k) {
        int count = random_n(24) + 1;
        box = (AuiFlex){{(int)random_n(129)-64,(int)random_n(129)-64,
                         random_n(900),random_n(900)},random_n(17),random_n(17),
                        random_n(2),random_n(2)};
        for (int i = 0; i < count; ++i) {
            int min = random_n(36);
            v[i] = (AuiFlexItem){min,min+(int)random_n(91),random_n(10),random_n(80),
                                 random_n(12),random_n(12),random_n(12),random_n(12),{1,2,3,4}};
        }
        memcpy(original, v, sizeof(v));
        memcpy(expected, v, sizeof(v));
        int n = reference(box, expected, count);
        assert(aui_flex(&box, v, count) == n);
        assert(!memcmp(v, n ? expected : original, sizeof(v)));
        if (n) {
            ++success;
            for (int i = 0; i < count; i++)
                hash = (hash * 33u) ^ (uint32_t)(v[i].rect.x + v[i].rect.y + v[i].rect.w);
        }
    }
    assert(success > 1000 && success < 11000);
    printf("flex %d/12000 %08" PRIx32 "\n", success, hash);
}
