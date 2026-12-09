/* Test the real poll path on an xkbcommon US layout. Tight timestamp
 * arithmetic is tested separately. This fixture only checks coarse bounds. */
#include "common.h"

static unsigned last_serial;
static AuiWindowEvent await_kind(int kind) {
    long deadline = milliseconds() + 1200;
    while (milliseconds() < deadline) {
        AuiWindowEvent e;
        /* No externally scheduled wakeups. poll(-1) must wake on repeat. */
        int n = aui_window_poll(window, &e, -1);
        assert(n >= 0);
        if (!n) continue;
        if (e.kind == kind) return e;
        assert(e.kind != AUI_WIN_CLOSE && e.kind != AUI_WIN_KEY);
    }
    fprintf(stderr, "No event %d in repeat phase %c\n", kind, phase);
    abort();
}

static void expect_key(unsigned code, int value) {
    AuiWindowEvent e = await_kind(AUI_WIN_KEY);
    if (e.code != code || e.value != value) {
        fprintf(stderr, "Repeat phase %c expected %x/%d, received %x/%d\n",
                phase, code, value, e.code, e.value);
        abort();
    }
    if (value == 2) {
        assert(e.serial == 0);
    } else {
        assert(e.serial && e.serial > last_serial);
        last_serial = e.serial;
    }
    if (code == 'A' || code == 'a') assert(e.unicode == code);
    if (code == 'A') assert(e.modifiers & 1);
    if (code == 'a' || !code) assert(!e.modifiers);
    if (!code) assert(!e.unicode);
}

static void quiet(long duration) {
    long end = milliseconds() + duration;
    for (;;) {
        long remaining = end - milliseconds();
        if (remaining <= 0) break;
        AuiWindowEvent e;
        int n = aui_window_poll(window, &e, (int)remaining);
        assert(n >= 0);
        if (n && (e.kind == AUI_WIN_KEY || e.kind == AUI_WIN_CLOSE)) {
            fprintf(stderr, "Unexpected key/close during repeat phase %c, %x/%d\n",
                    phase, e.code, e.value);
            abort();
        }
    }
}
static void change(char cmd) {
    request(cmd);
    await_kind(AUI_WIN_MOTION);
}

static void test_v4(void) {
    /* Start with 1500 ms delay, then switch to 40 ms. With no other fd
       activity, both this change and the next must wake poll(-1). */
    request('A');
    expect_key('a', 1);
    long start = milliseconds();
    request('F');
    expect_key('a', 2);
    assert(milliseconds() - start < 800);
    start = milliseconds();
    request('T');
    expect_key('a', 2);
    assert(milliseconds() - start < 800);
    change('Z');
    quiet(100);
    change('E');
    quiet(100); /* rate=0 stopped this key until a new press */
    request('a');
    expect_key('a', 0);
    change('Z');
    request('K');
    expect_key('a', 1);
    quiet(100);
    request('a');
    expect_key('a', 0);
    change('E');
    request('S');
    expect_key(0xffe1, 1);
    quiet(100);
    request('s');
    expect_key(0xffe1, 0);
    request('L');
    expect_key(0xff51, 1);
    expect_key(0xff51, 2);
    request('l');
    expect_key(0xff51, 0);
    quiet(100);
    request('B');
    expect_key(0xff08, 1);
    expect_key(0xff08, 2);
    request('b');
    expect_key(0xff08, 0);
    quiet(100);
    request('K');
    expect_key('a', 1);
    expect_key('a', 2);
    request('M');
    expect_key('A', 2);
    change('G');
    quiet(100); /* keymap replaced while A was still held */
    request('a');
    expect_key('a', 0); /* new map must not retain an old Shift mask */
    change('U');
    request('K');
    expect_key(0, 1); /* NO_KEYMAP must not use the previous layout */
    quiet(100);
    request('a');
    expect_key(0, 0);
    change('G');
    request('L');
    expect_key(0xff51, 1);
    expect_key(0xff51, 2);
    request('O');
    await_kind(AUI_WIN_BLUR);
    quiet(100);
    change('I');
    quiet(100); /* focus alone must not restart the last key */
    request('B');
    expect_key(0xff08, 1);
    expect_key(0xff08, 2);
    request('P');
    await_kind(AUI_WIN_BLUR);
    quiet(100);
}

int main(int argc, char **argv) {
    assert(argc == 2 && getenv("WAYLAND_SOCKET") && getenv("AUI_CONTROL"));
    control_fd = atoi(getenv("AUI_CONTROL"));
    window = aui_window_create("Repeat test", "org.auilib.RepeatTest", 100, 100);
    assert(window);
    next(AUI_WIN_RESIZE);
    AuiSurface s;
    assert(aui_window_begin(window, &s) == 1);
    memset(s.pixels, 0, (size_t)s.stride * s.height * 4);
    assert(aui_window_present(window));
    await_kind(AUI_WIN_MOTION);
    if (!strcmp(argv[1],"repeat-v1")) {
        request('A');
        expect_key('a', 1);
        quiet(550);
        request('a');
        expect_key('a', 0);
    } else test_v4();
    request('C');
    next(AUI_WIN_CLOSE);
    request('D');
    aui_window_destroy(window);
    return 0;
}
