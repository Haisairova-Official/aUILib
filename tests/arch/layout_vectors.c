/* Differential tests for layout, scroll, focus, popups and caption controls.
 * All traces are little-endian integers or whole initialized pixel buffers. */
#include "aui_widgets.h"
#include <assert.h>
#include <limits.h>
#include <stdio.h>

static uint32_t seed = 515315;
static uint32_t next(void) {
    seed = seed * 1664525u + 1013904223u;
    return seed;
}
static int pick(unsigned n) { return (int)((next() >> 8) % n); }
static int dimension(void) {
    static const int edges[] = {-1, 0, 1, 16384, 16385, INT_MAX};
    int kind = pick(30);
    return kind < 6 ? edges[kind] : pick(2048);
}
static void emit(const void *p, size_t n) {
    assert(fwrite(p, 1, n, stdout) == n);
}
static void number(int v) { emit(&v, sizeof v); }

static void layout(void) {
    for (int i = 0; i < 4000; ++i) {
        AuiRect p, child = {-1, -1, 0, 0};
        p.x = pick(512) - 256;
        p.y = pick(512) - 256;
        p.w = dimension();
        p.h = dimension();
        child.w = dimension();
        child.h = dimension();
        int horizontal = pick(6) - 1;
        int vertical = pick(6) - 1;
        number(aui_align(&p, &child, horizontal, vertical));
        emit(&child, sizeof child);
        AuiGrid g = {p, 0, 0, 0};
        g.columns = pick(45) - 2;
        g.rows = pick(70) - 1;
        g.gap = pick(7) - 1;
        number(aui_grid_cell(&g, pick(480) - 2, &child));
        emit(&child, sizeof child);
        AuiBox b = {p, 0, 0};
        b.gap = pick(9) - 1;
        b.vertical = pick(3);
        AuiSlot slots[12];
        for (int j = 0; j < 12; ++j) {
            slots[j].minimum = pick(48);
            slots[j].weight = i % 9 == 0 ? 0 : pick(8);
            slots[j].rect = p;
        }
        if (i % 10 == 0) slots[0].weight = dimension();
        if (i % 12 == 0) slots[0].minimum = dimension();
        number(aui_box(&b, slots, pick(14) - 1));
        emit(slots, sizeof slots);
        AuiRect popup = {0, 0, 0, 0};
        popup.w = dimension();
        popup.h = dimension();
        number(aui_popup(&p, &child, &popup, pick(9) - 1));
        emit(&popup, sizeof popup);
    }
}

static void scroll(void) {
    AuiScroll s = {0};
    for (int i = 0; i < 4000; ++i) {
        int content = i % 8 == 1 ? INT_MAX : dimension();
        int page = i % 8 == 2 ? INT_MAX : dimension();
        aui_scroll_range(&s, content, page);
        emit(&s, sizeof s);
        aui_scroll_by(&s, i % 4 == 0 ? (int)next() : pick(1001) - 500);
        emit(&s, sizeof s);
        AuiRect track = {-12, -23, 50, 0}, thumb;
        track.h = i % 10 == 0 ? INT_MAX : dimension();
        aui_scroll_thumb(&s, &track, &thumb);
        emit(&thumb, sizeof thumb);
        int x = track.x + pick(65);
        int y = (int)((unsigned)thumb.y + (unsigned)pick(150) - 36u);
        AuiRect rotated = {track.y, track.x, track.h, track.w};
        for (int j = 0; j < 4; ++j) {
            int down = j != 3;
            number(i & 1 ? aui_scroll_pointer(&s, &track, x, y, down)
                         : aui_hscroll_pointer(&s, &rotated, y, x, down));
            emit(&s, sizeof s);
            y = j == 1 ? (int)next() : track.y + pick(600) - 100;
        }
        int rows = pick(500) - 20;
        int height = dimension();
        number(aui_viewport(&s, rows, height, pick(32) - 4));
        emit(&s, sizeof s);
    }
}

static void window(void) {
    AuiSelect sel = {-1, -1, 0};
    for (int i = 0; i < 8000; ++i) {
        uint64_t mask = (uint64_t)next() << 32;
        mask |= next();
        if (i % 16 == 0) mask = 0;
        if (i % 16 == 1) mask = UINT64_C(1) << 63;
        number(aui_focus_next(mask, pick(70) - 3, i & 1));
        int command = i % 3 == 0 ? pick(72) - 6 : -1 - pick(6);
        number(aui_select(&sel, mask, command));
        emit(&sel, sizeof sel);
        AuiFrame frame = {100, 64, 0, 44, 26};
        frame.border = pick(16);
        int x = pick(110) - 5;
        int y = pick(72) - 4;
        number(aui_frame_hit(&frame, x, y));
        AuiCaption cap = {100, 0, 16, 16, 0, 2};
        cap.toggleWidth = pick(30) - 7;
        AuiRect rect[4];
        int n = aui_caption_layout(&cap, rect);
        number(n);
        emit(rect, sizeof rect);
        number(aui_hit(rect, n, x, y));
    }
}

static void painting(void) {
    enum { W = 55, H = 49, S = 59 };
    uint32_t pixels[S * H + 2];
    AuiSurface dst = {pixels + 1, W, H, S};
    AuiTheme theme = {0xfe1234ab, 0xbbcdef01, 0xff456789, 0x739854ab, 0xf2aabbcc, 0x77cccc99};
    AuiRect track = {4, 2, 7, 44}, rotated = {2, 4, 44, 7};
    for (int i = 0; i < 192; ++i) {
        for (int j = 0; j < S * H + 2; ++j) pixels[j] = next();
        AuiScroll s = {0};
        aui_scroll_range(&s, 2000, pick(2300));
        aui_scroll_by(&s, pick(2048));
        s.drag = pick(3);
        aui_scroll_paint(&dst, &s, &track, &theme);
        aui_hscroll_paint(&dst, &s, &rotated, &theme);
        AuiRect bar = {1, 35, 45, 8};
        aui_progress(&dst, &bar, pick(1200) - 100, &theme);
        AuiRect icon;
        icon.x = pick(40) - 16;
        icon.y = pick(40) - 16;
        icon.w = pick(96);
        icon.h = pick(96);
        aui_caption_icon(&dst, &icon, i % 5, next());
        emit(pixels, sizeof pixels);
    }
}

int main(void) {
    _Static_assert(sizeof(AuiRect) == 16 && sizeof(AuiSlot) == 24 &&
                   sizeof(AuiScroll) == 20 && sizeof(AuiSelect) == 12, "trace layout");
    layout();
    scroll();
    window();
    painting();
    return ferror(stdout);
}
