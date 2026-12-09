/* Build with profiles/decoration.json. Only draw and hit-test the last
 * acknowledged client controls. The manifest takes precedence over AUTO. */
#include "aui_decoration.h"
#include "aui_widgets.h"
#include <stdio.h>
#include <string.h>
#include <time.h>

typedef struct {
    AuiRect buttons[4];
    int count, flags, height;
} Caption;

static int policy(void *w, int preference) {
    return aui_window_decoration(w, aui_manifest()->handoff_window_controls
                                    ? AUI_DECOR_HANDOFF : preference);
}

static int paint(void *w, Caption *c) {
    AuiSurface s;
    int ok = aui_window_begin(w, &s);
    if (ok != 1) return ok;
    int z = aui_window_scale(w);
    c->flags = aui_window_decoration(w, AUI_DECOR_QUERY);
    c->count = c->height = 0;
    aui_round(&s, &(AuiRect){0, 0, s.width, s.height}, 0, 0xff122337);
    if (c->flags & AUI_DECOR_DRAW) {
        int h = (36*z + 60)/120, b = (44*z + 60)/120;
        if (3*b > s.width) b = s.width/3;
        c->height = h;
        c->count = aui_caption_layout(&(AuiCaption){s.width, 0, b, h, 0, 0}, c->buttons);
        uint32_t bg = (c->flags & AUI_DECOR_ACTIVE) ? 0xff23556a : 0xff33455a;
        aui_round(&s, &(AuiRect){0, 0, s.width, h}, 0, bg);
        for (int i = 0; i < c->count; ++i) {
            AuiRect r = c->buttons[i];
            if (i == 1 && (c->flags & AUI_DECOR_MAXIMIZED)) {
                int d = h/14;
                r.x += d;
                r.y -= d;
                aui_caption_icon(&s, &r, 2, 0xffffffff);
                r.x -= 2*d;
                r.y += 2*d;
                aui_round(&s, &(AuiRect){r.x+r.w/2-2*d, r.y+r.h/2-2*d, 4*d, 4*d}, 0, bg);
            }
            aui_caption_icon(&s, &r, i+1, 0xffffffff);
        }
    }
    return aui_window_present(w) ? 1 : -1;
}

static int press(void *w, const Caption *c, int x, int y) {
    if (y < 0 || y >= c->height || !(aui_window_decoration(w, AUI_DECOR_QUERY) & AUI_DECOR_DRAW))
        return 0;
    int action = AUI_WIN_MOVE;
    switch (aui_hit(c->buttons, c->count, x, y)) {
    case 1: return 1;
    case 2: action = c->flags & AUI_DECOR_MAXIMIZED ? AUI_WIN_RESTORE : AUI_WIN_MAXIMIZE; break;
    case 3: action = AUI_WIN_MINIMIZE; break;
    }
    aui_window_action(w, action, 0);
    return 0;
}

static long now(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return ts.tv_sec*1000 + ts.tv_nsec/1000000;
}

int main(int argc, char **argv) {
    if (!aui_manifest()->open_window) return 0;
    int probe = argc == 2 && !strcmp(argv[1], "--probe");
    void *w = aui_window_create("aUILib", "org.auilib.Decoration", 480, 270);
    if (!w || policy(w, AUI_DECOR_AUTO) < 0) return 1;
    Caption c = {0};
    int result = 0, dirty = 1, stage = 0, mapped = 0;
    long deadline = now() + 3000;
    for (;;) {
        AuiWindowEvent e = {0};
        int n = aui_window_poll(w, &e, dirty ? 0 : probe ? 40 : -1);
        if (n < 0) { result = 2; break; }
        if (e.kind == AUI_WIN_CLOSE) break;
        if (e.kind == AUI_WIN_RESIZE || e.kind == AUI_WIN_READY) dirty = 1;
        if (e.kind == AUI_WIN_BUTTON && e.value && e.code == 0x110 && press(w, &c, e.x, e.y)) break;
        if (dirty) {
            int ok = paint(w, &c);
            if (ok < 0) { result = 3; break; }
            dirty = 0;
            if (probe && ok) {
                if (!mapped) { mapped = 1; deadline = now()+250; }
                printf("stage=%d flags=%d buttons=%d scale=%d\n",
                       stage, c.flags, c.count, aui_window_scale(w));
                fflush(stdout);
            }
        }
        if (!probe || now() < deadline) continue;
        if (!mapped) { result = 4; break; }
        /* Exercise asynchronous requests in isolated test compositors. */
        switch (++stage) {
        case 1: aui_window_action(w, AUI_WIN_MAXIMIZE, 0); break;
        case 2: aui_window_action(w, AUI_WIN_RESTORE, 0); break;
        case 3: policy(w, AUI_DECOR_CLIENT); break;
        case 4: policy(w, AUI_DECOR_AUTO); break;
        default: goto done;
        }
        dirty = 1;
        deadline = now()+450;
    }
done:
    aui_window_destroy(w);
    return result;
}
