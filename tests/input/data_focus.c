/* Deliver the same seat callbacks to two real listener tables. Only the
 * compositor and objects on the wire are simulated. No desktop is opened. */
#include "aui_native.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <wayland-client.h>

#ifdef AUI_PLATFORM_WLKEYBOARD
#define keys aui_key_listener
#else
#define keys aui_clip_listener
#endif
extern const struct wl_keyboard_listener keys;
extern void aui_clip_selection(void *, void *, void *);
extern void aui_drag_enter(void *, void *, unsigned, void *, int, int, void *);
extern void aui_drag_motion(void *, void *, unsigned, int, int);
extern void aui_drag_leave(void *, void *);
extern void aui_drag_drop(void *, void *);
static int destroyed;

struct wl_proxy *wl_proxy_marshal_array_flags(struct wl_proxy *proxy, uint32_t opcode,
        const struct wl_interface *interface, uint32_t version,
        uint32_t flags, union wl_argument *args) {
    (void)version;
    (void)args;
    assert(proxy && !interface);
    assert(opcode == WL_DATA_OFFER_DESTROY && flags == WL_MARSHAL_FLAG_DESTROY);
    ++destroyed;
    return NULL;
}

typedef unsigned char *Window;
#define PTR(w, name) (*(void **)((w) + TEST_##name))
#define NUM(w, name) (*(unsigned *)((w) + TEST_##name))
static void *offer(Window w) {
    struct Offer { void *proxy; unsigned mask, actions, preferred, pad; void *owner; };
    struct Offer *o = calloc(1, sizeof(*o));
    assert(o && !PTR(w, DATA_PENDING));
    o->proxy = o;
    o->mask = 1;
    o->owner = w;
    PTR(w, DATA_PENDING) = o;
    return o;
}

static AuiWindowEvent next(Window w, int kind) {
    assert(NUM(w, HEAD) < NUM(w, TAIL));
    AuiWindowEvent e = ((AuiWindowEvent *)(w + TEST_QUEUE))[NUM(w, HEAD)++];
    assert(e.kind == kind);
    return e;
}
static void empty(Window w) {
    assert(NUM(w, HEAD) == NUM(w, TAIL));
}
static void enter(Window w, Window which) {
    keys.enter(w, NULL, 5, PTR(which, SURF), NULL);
}
static void leave(Window w, Window which) {
    keys.leave(w, NULL, 6, PTR(which, SURF));
}
static void blur(Window w) {
    assert(next(w, AUI_WIN_SELECTION).value == 0);
#ifdef AUI_PLATFORM_WLKEYBOARD
    next(w, AUI_WIN_BLUR);
#endif
    empty(w);
    assert(aui_clipboard_request(w) == 0);
}

int main(void) {
    Window a = calloc(1, TEST_WINDOW_BYTES), b = calloc(1, TEST_WINDOW_BYTES);
    assert(a && b);
    PTR(a, WG_CHILD) = b;
    PTR(b, WG_PARENT) = a;
    PTR(a, SURF) = PTR(a, KEYDEV) = a;
    PTR(b, SURF) = PTR(b, KEYDEV) = b;
    NUM(a, SCALE) = NUM(b, SCALE) = 120;
    /* Wayland permits selection before enter. A transfer within a single
     * client may switch keyboard focus without sending another selection. */
    aui_clip_selection(a, NULL, offer(a));
    aui_clip_selection(b, NULL, offer(b));
    empty(a);
    empty(b);
    assert(!aui_clipboard_request(a) && !aui_clipboard_request(b));
    enter(a, a);
    enter(b, a);
    assert(next(a, AUI_WIN_SELECTION).value == 1);
    leave(a, b);
    empty(a);
    empty(b);
    assert(a[TEST_WG_KEY] && !b[TEST_WG_KEY]);
    leave(a, a);
    leave(b, a);
    blur(a);
    empty(b);
    enter(a, b);
    enter(b, b);
    assert(next(b, AUI_WIN_SELECTION).value == 1);
    empty(a);
    assert(!a[TEST_WG_KEY] && b[TEST_WG_KEY]);
    aui_clip_selection(a, NULL, NULL);
    aui_clip_selection(b, NULL, NULL);
    empty(a);
    assert(next(b, AUI_WIN_SELECTION).value == 0);
    assert(destroyed == 2);

    /* A non-target window must destroy the pending offer and stay silent
     * even if the compositor subsequently sends motion, drop and leave. */
    aui_drag_enter(a, NULL, 21, PTR(b, SURF), -256, 768, offer(a));
    aui_drag_enter(b, NULL, 21, PTR(b, SURF), -256, 768, NULL);
    assert(!PTR(a, DATA_PENDING) && !PTR(a, DRAG_OFFER) && destroyed == 3);
    AuiWindowEvent e = next(b, AUI_WIN_DRAG_ENTER);
    assert(e.serial == 21 && e.x == -1 && e.y == 3);
    aui_drag_motion(a, NULL, 7, 256, -512);
    aui_drag_motion(b, NULL, 7, 256, -512);
    e = next(b, AUI_WIN_DRAG_MOTION);
    assert(e.x == 1 && e.y == -2);
    aui_drag_drop(a, NULL);
    aui_drag_leave(a, NULL);
    aui_drag_leave(b, NULL);
    next(b, AUI_WIN_DRAG_LEAVE);
    empty(a);
    empty(b);
    free(a);
    free(b);
    puts("group data: selection before focus, sibling handoff and drag filtering OK");
    return 0;
}
