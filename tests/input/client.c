#include "common.h"
static void key(int sym, int serial, int down) {
    AuiWindowEvent e = next(AUI_WIN_KEY);
    assert(e.code == (unsigned)sym && e.value == down && e.serial == (unsigned)serial);
    if (down) assert(e.unicode == (unsigned)sym);
}
int main(int argc, char **argv) {
    assert(argc == 2 && getenv("WAYLAND_SOCKET") && getenv("AUI_CONTROL"));
    control_fd = atoi(getenv("AUI_CONTROL"));
    int multi = !strcmp(argv[1], "seats");
    window = aui_window_create("aUILib isolated input test", "org.auilib.InputTest", 100, 100);
    assert(window);
    next(AUI_WIN_RESIZE);
    assert(aui_window_scale(window) == (multi ? 210 : 120));
    AuiSurface s;
    assert(aui_window_begin(window, &s) == 1);
    assert(s.width == (multi ? 378 : 216) && s.height == (multi ? 224 : 128));
    memset(s.pixels, 0, (size_t)s.stride * s.height * 4);
    assert(aui_window_present(window));
    AuiWindowEvent e = next(AUI_WIN_MOTION);
    assert(e.x == (multi ? 7 : 4) && e.y == (multi ? 14 : 8));
    e = next(AUI_WIN_MOTION);
    assert(e.x == (multi ? 21 : 12) && e.y == (multi ? 28 : 16));
    e = next(AUI_WIN_BUTTON);
    assert(e.code == 0x110 && e.serial == 43 && e.value == 1);
    e = next(AUI_WIN_BUTTON);
    assert(e.code == 0x110 && e.serial == 44 && e.value == 0);
    e = next(AUI_WIN_WHEEL);
    assert(e.code == 0 && e.value == -3 * 256);
    key('a', 45, 1);
    key('a', 46, 0);
    next(AUI_WIN_BLUR);
    next(AUI_WIN_LEAVE);
    request('Q');
    next(AUI_WIN_RESET);
    /* Drain the burst so seat removal must emit a distinct reset. */
    int n;
    while ((n = aui_window_poll(window, &e, 0)) == 1) assert(e.kind == AUI_WIN_MOTION);
    assert(n == 0);
    if (multi) {
        request('R');
        next(AUI_WIN_RESET);
        assert(!aui_window_action(window, AUI_WIN_MOVE, 0));
        next(AUI_WIN_MOTION);
        key('b', 91, 1);
        key('b', 92, 0);
    }
    request('C');
    next(AUI_WIN_CLOSE);
    request('D');
    aui_window_destroy(window);
    return 0;
}
