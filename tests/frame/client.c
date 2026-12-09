#include "aui_frame.h"
#include "../input/common.h"
#include <limits.h>

#ifdef COUNT_PROXIES
/* The static build also checks that even the final outstanding proxy was
 * destroyed locally. wl_callback has no client-side destructor request. */
struct wl_proxy;
extern const char *wl_proxy_get_class(struct wl_proxy *);
extern void __real_wl_proxy_destroy(struct wl_proxy *);
static int disposed;
void __wrap_wl_proxy_destroy(struct wl_proxy *proxy) {
    if (!strcmp(wl_proxy_get_class(proxy), "wl_callback")) ++disposed;
    __real_wl_proxy_destroy(proxy);
}
#endif

static AuiSurface surface;
static void draw(int step, int slot) {
    assert(aui_window_slot(window) == -1);
    assert(!aui_window_frame(window,NULL));
    assert(aui_window_begin(window,&surface) == 1 && aui_window_slot(window) == slot);
    assert(surface.width == 144 && surface.height == 96);
    surface.pixels[74 * surface.stride + 110] = 0xff000000u + step;
    AuiRect delta = {110,74,34,22};
    if (step == 2) {
        const AuiRect invalid[] = {{-1,0,1,1},{0,-1,1,1},{0,0,0,1},{0,0,1,0},
            {0,0,INT_MAX,1},{INT_MAX,0,1,1},{0,INT_MAX,1,INT_MAX},{110,75,34,22}};
        for (unsigned i = 0; i < sizeof invalid / sizeof *invalid; ++i)
            assert(!aui_window_frame(window,&invalid[i]));
    }
    if (step == 3) {
        /* A release made this slot available before the previous callback. */
        assert(!aui_window_frame(window,&delta));
    } else {
        assert(aui_window_frame(window,step == 2 || step == 4 ? &delta : NULL) == 1);
        assert(!aui_window_frame(window,NULL));
    }
    assert(aui_window_present(window) && aui_window_slot(window) == -1);
    assert(!aui_window_present(window));
    char ack;
    assert(read(control_fd,&ack,1) == 1 && ack == '0' + step);
}

static void expect(int kind, uint32_t code) {
    AuiWindowEvent event;
    assert(aui_window_poll(window,&event,1000) == 1);
    assert(event.kind == kind);
    if (kind == AUI_WIN_FRAME) assert(event.code == code);
}

int main(void) {
    assert(aui_window_slot(NULL) == -1 && !aui_window_frame(NULL,NULL));
    control_fd = atoi(getenv("AUI_CONTROL"));
    window = aui_window_create(NULL,NULL,96,64);
    assert(window && aui_window_scale(window) == 180);
    next(AUI_WIN_RESIZE);
    AuiWindowEvent event;
    while (aui_window_poll(window,&event,0) == 1) assert(event.kind == AUI_WIN_RESIZE);
    draw(1,0);
    expect(AUI_WIN_FRAME,0xfffffff0u);
    draw(2,1);
    assert(!aui_window_begin(window,&surface) && aui_window_slot(window) == -1);
    expect(AUI_WIN_READY,0);
    draw(3,1);
    assert(!aui_window_begin(window,&surface));
    expect(AUI_WIN_FRAME,7);
    expect(AUI_WIN_READY,0);
    for (int step = 4; step <= 5; ++step) {
        draw(step,step-4);
        expect(AUI_WIN_FRAME,step+37);
        expect(AUI_WIN_RESET,0);
        assert(!aui_window_poll(window,&event,0));
    }
    draw(6,0);
    expect(AUI_WIN_CLOSE,0);
    aui_window_destroy(window);
#ifdef COUNT_PROXIES
    assert(disposed == 5);
#endif
    request('D');
}
