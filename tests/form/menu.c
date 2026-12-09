#include "aui_flex.h"
#include <assert.h>
#include <inttypes.h>
#include <limits.h>
#include <stdio.h>
#include <string.h>

_Static_assert(sizeof(AuiMenu) == 40 && sizeof(AuiMenuSpec) == 64, "menu ABI");
static AuiMenu menu = {.choice={-1,-1,0}};
static AuiMenuSpec spec = {{7,10,200,108},{175,28,28,20},0x25,6,20,90,2,100};
static int focus = 31;
static int send(int kind, int x, int y) {
    AuiMenuEvent ev = {kind,x,y};
    return aui_menu(&menu, &spec, &ev, &focus);
}
static int key(int kind) { return send(kind, 0, 0); }
static void active(int highlight, int first, int visible) {
    assert(menu.choice.open == 1 && menu.choice.highlight == highlight);
    assert(menu.first == first && menu.visible == visible);
    assert(focus == spec.focus_id);
}
static void inactive(int selected, int restored) {
    assert(!menu.choice.open && menu.choice.selected == selected);
    assert(!menu.visible && !menu.first && focus == restored);
}
static int scale(int n, int dpi) { return (n * dpi + 48) / 96; }
static uint64_t seed = UINT64_C(0xfeb472c0f3451);
static uint64_t next(void) {
    seed ^= seed << 13;
    seed ^= seed >> 7;
    seed ^= seed << 17;
    return seed;
}

int main(void) {
    AuiMenuEvent ev = {AUI_OPEN,0,0};
    assert(!aui_menu(NULL, &spec, &ev, &focus));
    assert(!aui_menu(&menu, NULL, &ev, &focus));
    assert(!aui_menu(&menu, &spec, NULL, &focus));
    assert(!aui_menu(&menu, &spec, &ev, NULL));
    assert(!key(AUI_NEXT) && !key(AUI_CANCEL) && !key(AUI_MENU_BLUR));
    assert(!send(AUI_MENU_TAP, 174,28));
    assert(!send(AUI_MENU_TAP, 203,28));
    assert(send(AUI_MENU_TAP, 175,28) == AUI_MENU_HANDLED);
    assert(menu.rect.x == 117 && menu.rect.y == 50 && menu.rect.h == 60);
    active(0,0,3);
    assert(key(AUI_NEXT) == AUI_MENU_HANDLED);
    active(2,0,3);
    assert(key(AUI_NEXT) == AUI_MENU_HANDLED);
    active(5,3,3);
    assert(key(AUI_NEXT) == AUI_MENU_HANDLED);
    active(0,0,3);
    assert(key(AUI_PREV) == AUI_MENU_HANDLED);
    active(5,3,3);
    assert(key(AUI_COMMIT) == 6);
    inactive(5,31);
    assert(key(AUI_OPEN) == AUI_MENU_HANDLED);
    assert(key(AUI_COMMIT) == 6); /* activate even without a selection change */
    inactive(5,31);
    focus = 0;
    assert(key(AUI_OPEN) == AUI_MENU_HANDLED);
    assert(key(AUI_OPEN) == AUI_MENU_HANDLED); /* do not overwrite saved focus */
    assert(key(AUI_NEXT) == AUI_MENU_HANDLED);
    assert(send(AUI_MENU_HOVER, 117, 90) == AUI_MENU_HANDLED);
    active(2,0,3);
    assert(send(AUI_MENU_TAP, 117, 70) == AUI_MENU_HANDLED); /* disabled */
    active(2,0,3);
    assert(send(AUI_MENU_TAP, 117, 50) == 1);
    inactive(0,0);
    for (int i = 0; i < 3; i++) {
        focus = i ? 71 : -1;
        assert(key(AUI_OPEN) == AUI_MENU_HANDLED);
        assert(key(AUI_NEXT) == AUI_MENU_HANDLED);
        int result = i == 0 ? key(AUI_CANCEL) : i == 1 ? key(AUI_MENU_BLUR) :
            send(AUI_MENU_TAP, menu.rect.x + menu.rect.w, menu.rect.y);
        assert(result == AUI_MENU_CLOSED);
        inactive(0,i ? 71 : -1);
    }
    spec.anchor.y = 103;
    spec.width = 0;
    assert(key(AUI_OPEN) == AUI_MENU_HANDLED);
    assert(menu.rect.w == 28 && menu.rect.h == 80 && menu.rect.y == 21);
    active(0,0,4);
    spec.enabled = UINT64_C(1) << 5;
    assert(key(AUI_MENU_LAYOUT) == AUI_MENU_HANDLED);
    active(5,2,4);
    spec.enabled = UINT64_C(1) << 6; /* masked out by count */
    assert(key(AUI_MENU_LAYOUT) == AUI_MENU_CLOSED);
    inactive(0,71);
    assert(!key(AUI_OPEN));
    spec.count = 64;
    spec.enabled = (UINT64_C(1) << 63) | 1;
    assert(key(AUI_OPEN) == AUI_MENU_HANDLED);
    assert(key(AUI_PREV) == AUI_MENU_HANDLED);
    active(63,60,4);
    assert(send(AUI_MENU_TAP, menu.rect.x, menu.rect.y + 79) == 64);
    inactive(63,71);
    assert(key(AUI_OPEN) == AUI_MENU_HANDLED);
    spec.viewport.h = 10;
    assert(key(AUI_MENU_LAYOUT) == AUI_MENU_CLOSED);
    inactive(63,71);
    spec.viewport.h = 300;
    spec.row_height = 0;
    assert(!key(AUI_OPEN));
    spec.row_height = 20;
    spec.count = 65;
    assert(!key(AUI_OPEN));
    spec.count = 3;
    spec.width = INT_MAX;
    assert(!key(AUI_OPEN));
    spec.width = 10;
    spec.gap = -1;
    assert(!key(AUI_OPEN));

    /* A long host-measured label is clipped to the viewport. Truncation
     * only removes complete rows, even after a fractional scale change. */
    const int dpis[] = {96,120,168,192};
    const char *label = "导出所有选中的图形资源到指定目录";
    for (int i = 0; i < 4; ++i) {
        int dpi = dpis[i], rh = scale(21,dpi);
        spec = (AuiMenuSpec){{0,0,scale(88,dpi),scale(129,dpi)},
            {scale(28,dpi),scale(16,dpi),scale(50,dpi),scale(18,dpi)},
            0x2d,6,rh,scale((int)strlen(label)/3*16,dpi),scale(2,dpi),42};
        assert(key(AUI_OPEN) == AUI_MENU_HANDLED);
        assert(menu.rect.x == 0 && menu.rect.w == spec.viewport.w);
        assert(menu.rect.h == menu.visible * rh && menu.visible == 4);
        assert(key(AUI_PREV) == AUI_MENU_HANDLED);
        assert(menu.choice.highlight == 5);
        assert(key(AUI_CANCEL) == AUI_MENU_CLOSED);
        inactive(63,71);
    }

    /* Random command streams, including changes to the enabled mask,
     * clipping, scrolling, pointer activation and keyboard reactivation. */
    uint32_t hash = 0;
    int activated = 0;
    for (int i = 0; i < 20000; ++i) {
        uint64_t r = next();
        if (!(i % 9)) {
            spec.count = (int)(r % 64) + 1;
            spec.enabled = next();
            spec.row_height = (int)(next() % 70) + 1;
            spec.anchor.y = next() % 230;
            spec.viewport.h = 240;
        }
        int op = menu.choice.open ? -(int)(r % 9) - 1 : AUI_OPEN;
        int x = (int)(next() % 220) - 10, y = (int)(next() % 270) - 20;
        int old = menu.choice.selected;
        int ret = send(op,x,y);
        if (menu.choice.open) {
            int h = menu.choice.highlight;
            assert(focus == 42 && h >= 0 && h < spec.count);
            assert(spec.enabled & (UINT64_C(1) << h));
            assert(menu.first >= 0 && menu.first <= h && h < menu.first + menu.visible);
            assert(menu.first + menu.visible <= spec.count);
            assert(menu.rect.h == menu.visible * spec.row_height);
            assert(menu.rect.y >= 0 && menu.rect.y + menu.rect.h <= spec.viewport.h);
        } else assert(focus == 71);
        if (ret > 0) {
            assert(ret <= spec.count && (spec.enabled & (UINT64_C(1) << (ret-1))));
            assert(menu.choice.selected == ret-1 && !menu.choice.open);
            ++activated;
        } else assert(menu.choice.selected == old);
        hash = hash * 33u + (unsigned)ret + (unsigned)menu.choice.highlight * 97u + menu.first;
    }
    assert(activated > 1000);
    printf("menu %d activations %08" PRIx32 "\n", activated, hash);
}
