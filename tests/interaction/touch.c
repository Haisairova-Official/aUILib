/* Host-only traces for every touch extension combination. */
#include "aui_touch.h"
#include <assert.h>
#include <limits.h>
#include <stdio.h>
#include <string.h>

_Static_assert(sizeof(AuiContact) == 32 && sizeof(AuiTouchEvent) == 24, "contact ABI");
_Static_assert(sizeof(AuiTouchResult) == 32 && sizeof(AuiKinetic) == 20, "gesture ABI");

#if !defined(AUI_SELECT) || defined(AUI_USE_TOUCH)
static AuiContact slots[2];
static AuiTouchResult result;
static unsigned hash = 2166136261u;
static void mix(unsigned v) { hash = (hash ^ v) * 16777619u; }
static int send(int kind, int id, int x, int y, uint32_t time) {
    AuiTouchEvent e = {kind, id, x, y, time, 4};
    int k = aui_touch(slots, 2, &e, &result);
    assert(result.kind == k);
    mix(k);
    if (k > 0) {
        assert(result.id == id && result.x == x && result.y == y && result.time_ms == time);
        mix(result.dx);
        mix(result.dy);
        mix(result.elapsed_ms);
    }
    return k;
}

static void contacts(void) {
    AuiTouchEvent bad = {AUI_TOUCH_DOWN, 0, 1, 2, 10, 4};
    assert(aui_touch(NULL, 1, &bad, &result) == AUI_TOUCH_INVALID);
    assert(aui_touch(slots, 0, &bad, &result) == AUI_TOUCH_INVALID);
    assert(aui_touch(slots, 4097, &bad, &result) == AUI_TOUCH_INVALID);
    assert(aui_touch(slots, 1, NULL, &result) == AUI_TOUCH_INVALID);
    assert(aui_touch(slots, 1, &bad, NULL) == AUI_TOUCH_INVALID);
    bad.slop = -1;
    assert(aui_touch(slots, 1, &bad, &result) == AUI_TOUCH_INVALID);
    assert(send(AUI_TOUCH_TIMER, 0, 0, 0, 2) == AUI_TOUCH_INVALID);
    assert(send(AUI_TOUCH_DOWN, 0, INT_MIN, 0, 2) == AUI_TOUCH_INVALID);
    assert(send(AUI_TOUCH_DOWN, 0, 0, INT_MAX, 2) == AUI_TOUCH_INVALID);

    assert(send(AUI_TOUCH_DOWN, 0, 10, 10, 10) == AUI_TOUCH_DOWN);
    assert(send(AUI_TOUCH_DOWN, 0, 80, 10, 11) == AUI_TOUCH_NONE);
    assert(send(AUI_TOUCH_MOVE, 0, 14, 6, 12) == AUI_TOUCH_NONE);
    assert(send(AUI_TOUCH_UP, 0, 50, 50, 11) == AUI_TOUCH_NONE);
    assert(send(AUI_TOUCH_UP, 0, 12, 9, 13) == AUI_TOUCH_TAP);
    assert(send(AUI_TOUCH_UP, 0, 12, 9, 14) == AUI_TOUCH_NONE);

    /* A crossing pair must not exchange owners. Neither release may tap. */
    assert(send(AUI_TOUCH_DOWN, 1001, 0, 3, 21) == AUI_TOUCH_DOWN);
    assert(send(AUI_TOUCH_DOWN, INT_MIN, 100, 3, 22) == AUI_TOUCH_DOWN);
    assert(send(AUI_TOUCH_DOWN, 3, 70, 70, 23) == AUI_TOUCH_INVALID);
    assert(send(AUI_TOUCH_MOVE, INT_MIN, 20, 3, 24) == AUI_TOUCH_DRAG);
    assert(result.dx == -80 && result.elapsed_ms == 2);
    assert(send(AUI_TOUCH_MOVE, 1001, 80, 8, 24) == AUI_TOUCH_DRAG);
    assert(result.dx == 80 && result.dy == 5 && result.elapsed_ms == 3);
    assert(send(AUI_TOUCH_UP, 1001, 0, 3, 25) == AUI_TOUCH_END);
    assert(result.dx == -80);
    assert(send(AUI_TOUCH_CANCEL, INT_MIN, 0, 0, 0) == AUI_TOUCH_CANCEL);
    assert(send(AUI_TOUCH_UP, INT_MIN, 20, 3, 30) == AUI_TOUCH_NONE);
    assert(send(AUI_TOUCH_DOWN, 7, 2, 2, 29) == AUI_TOUCH_DOWN);
    assert(send(AUI_TOUCH_UP, 7, 2, 7, 30) == AUI_TOUCH_END);
    assert(result.dy == 5);

    /* Rotation, blur and hand-off to system gestures all reset the table. */
    for (int cycle = 0; cycle < 3; ++cycle) {
        assert(send(AUI_TOUCH_DOWN, 11, 1, 2, 99) == AUI_TOUCH_DOWN);
        assert(send(AUI_TOUCH_DOWN, 12, 1, 2, 99) == AUI_TOUCH_DOWN);
        assert(send(AUI_TOUCH_MOVE, 12, 1, 200, 100) == AUI_TOUCH_DRAG);
        assert(send(AUI_TOUCH_CANCEL_ALL, 0, 0, 0, 0) == AUI_TOUCH_CANCEL_ALL);
        assert(!slots[0].state && !slots[1].state);
        assert(!send(AUI_TOUCH_UP, 11, 1, 2, 101));
        assert(!send(AUI_TOUCH_UP, 12, 1, 2, 101));
    }
}

#if !defined(AUI_SELECT) || defined(AUI_USE_LONGPRESS)
static void hold(void) {
    AuiTouchEvent timer = {AUI_TOUCH_TIMER, 19, 0, 0, 49, 0};
    assert(send(AUI_TOUCH_DOWN, 19, 0, 0, UINT32_MAX-49) == AUI_TOUCH_DOWN);
    assert(!aui_long_press(slots, 2, &timer, 100));
    timer.time_ms++;
    assert(!aui_long_press(slots, 2, &timer, UINT32_MAX));
    assert(aui_long_press(slots, 2, &timer, 100) == AUI_TOUCH_HELD);
    assert(!aui_long_press(slots, 2, &timer, 100));
    assert(!send(AUI_TOUCH_MOVE, 19, 80, 80, 90));
    assert(send(AUI_TOUCH_UP, 19, 80, 80, 110) == AUI_TOUCH_END);
    assert(result.dx == 0 && result.dy == 0);
    assert(!aui_long_press(slots, 2, &timer, 0));
    assert(send(AUI_TOUCH_DOWN, 19, 0, 0, 0) == AUI_TOUCH_DOWN);
    assert(send(AUI_TOUCH_MOVE, 19, 5, 0, 8) == AUI_TOUCH_DRAG);
    assert(!aui_long_press(slots, 2, &timer, 0));
    assert(send(AUI_TOUCH_CANCEL_ALL, 0, 0, 0, 100) == AUI_TOUCH_CANCEL_ALL);
    assert(!aui_long_press(slots, 2, &timer, 0));
}
#endif

#if !defined(AUI_SELECT) || defined(AUI_USE_GESTURESCROLL)
static void scrolling(void) {
    AuiScroll v = {200, 50, 120, 0, 0}, h = v;
    assert(send(AUI_TOUCH_DOWN, 33, 100, 0, 100) == AUI_TOUCH_DOWN);
    assert(!aui_gesture_scroll(&v, &result, 0));
    assert(send(AUI_TOUCH_MOVE, 33, 60, 100, 101) == AUI_TOUCH_DRAG);
    assert(aui_gesture_scroll(&v, &result, 0) && v.pos == 20);
    assert(aui_gesture_scroll(&h, &result, 1) && h.pos == 150);
    assert(send(AUI_TOUCH_UP, 33, 40, 140, 102) == AUI_TOUCH_END);
    assert(aui_gesture_scroll(&v, &result, 0) && !v.pos);
    assert(!aui_gesture_scroll(&h, &result, 1) && h.pos == 150);
}
#endif

#if !defined(AUI_SELECT) || defined(AUI_USE_INERTIA)
static void fling(void) {
    AuiKinetic k = {0};
    /* +1000 px/s to rest in 250 ms. Area under the curve is 125 pixels.
     * Vary the frame interval, axis, sign and timestamp wrap point. */
    for (int i = 0; i < 4; ++i) {
        int axis = i & 1, movement = i < 2 ? 10 : -10;
        uint32_t t = i & 1 ? 0x7ffffff0u : 0xfffffff0u;
        assert(send(AUI_TOUCH_DOWN, 2, 0, 0, t) == AUI_TOUCH_DOWN);
        assert(!aui_inertia(&k, &result, 0, axis) && k.mode == 1);
        int x = axis ? movement : 0;
        int y = axis ? 0 : movement;
        assert(send(AUI_TOUCH_MOVE, 2, x, y, t + 10) == AUI_TOUCH_DRAG);
        assert(!aui_inertia(&k, &result, 0, axis));
        t += 11;
        assert(send(AUI_TOUCH_UP, 2, x, y, t) == AUI_TOUCH_END);
        assert(!aui_inertia(&k, &result, 0, axis) && k.mode == 2);
        assert(!aui_inertia(&k, NULL, t - 1, axis) && k.stamp_ms == t);
        int distance = 0;
        for (int j = 0; j < 300 && k.mode == 2; ++j) {
            t += (i & 1) ? 17 : 1;
            distance += aui_inertia(&k, NULL, t, axis);
            mix(distance);
        }
        assert(k.mode == 0 && distance == (i < 2 ? -125 : 125));
    }
    AuiTouchResult e = {.kind = AUI_TOUCH_DOWN, .id = 0};
    aui_inertia(&k, &e, 0, 0);
    e.kind = AUI_TOUCH_END;
    e.dy = INT_MAX;
    aui_inertia(&k, &e, 0, 0);
    assert(k.mode == 2 && k.speed == -8192);
    assert(!aui_inertia(&k, NULL, 251, 0) && !k.mode);
    e.kind = AUI_TOUCH_DOWN;
    aui_inertia(&k, &e, 0, 0);
    e.kind = AUI_TOUCH_CANCEL_ALL;
    e.id = 42;
    aui_inertia(&k, &e, 0, 0);
    assert(!k.mode && !k.speed && !k.carry);
}
#endif

static unsigned seed = 0xfff123;
static unsigned next(void) {
    seed = seed * 1664525u + 1013904223u;
    return seed >> 8;
}
static void trials(void) {
    uint32_t time = UINT32_MAX - 400;
#if !defined(AUI_SELECT) || defined(AUI_USE_INERTIA)
    AuiKinetic k = {0};
#endif
    for (int i = 0; i < 20000; ++i) {
        int id = next() % 3;
        int kind = next() % 3 + 1;
        if (i % 37 == 0) kind = AUI_TOUCH_CANCEL;
        if (i % 773 == 0) kind = AUI_TOUCH_CANCEL_ALL;
        time += next() % 50;
        int x = next() % 200;
        int y = next() % 200;
        send(kind, id, x, y, time);
#if !defined(AUI_SELECT) || defined(AUI_USE_LONGPRESS)
        AuiTouchEvent timer = {AUI_TOUCH_TIMER, id, x, y, time, 0};
        mix(aui_long_press(slots, 2, &timer, 150));
#endif
#if !defined(AUI_SELECT) || defined(AUI_USE_INERTIA)
        if (result.kind > 0) aui_inertia(&k, &result, time, 0);
        mix(aui_inertia(&k, NULL, time, 0));
        mix(k.speed);
        mix(k.carry);
#endif
    }
}
#endif

int main(void) {
#if !defined(AUI_SELECT) || defined(AUI_USE_TOUCH)
    contacts();
#if !defined(AUI_SELECT) || defined(AUI_USE_LONGPRESS)
    hold();
#endif
#if !defined(AUI_SELECT) || defined(AUI_USE_GESTURESCROLL)
    scrolling();
#endif
#if !defined(AUI_SELECT) || defined(AUI_USE_INERTIA)
    fling();
#endif
    trials();
    printf("touch: stable contacts, cancellation, tap/drag and 20000 samples %08x\n", hash);
#endif
    return 0;
}
