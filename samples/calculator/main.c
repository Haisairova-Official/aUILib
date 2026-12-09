/* C application. The window, text shaping adapter, layout, drawing and hit
 * testing come from the assembly modules selected in auimanifest.json. */
#define _POSIX_C_SOURCE 200809L
#include "aui_decoration.h"
#include "aui_widgets.h"
#include "calc.h"
#include <math.h>
#include <stdlib.h>
#include <time.h>
#include <stdio.h>
#include <string.h>

enum { KEYS = 20, THEME = KEYS, CLOSE, ZOOM, MINIMIZE, TARGETS };
static const char actions[] = "CB%/789*456-123+~0.=";
static const char *const labels[KEYS] = {"AC", "⌫", "%", "÷", "7", "8", "9", "×", "4", "5",
                                         "6",  "−", "1", "2", "3", "+", "±", "0", ".", "="};
typedef struct {
    uint32_t paper, ink, muted, num, fn, op, accent, op_ink, edge, hover, down;
} Palette;
static const Palette palettes[] = {
    {0xfff4f4f2, 0xff222322, 0xff757674, 0xffffffff, 0xffe6e7e4, 0xffffe4d4, 0xfff56326, 0xffbe420e,
     0xffdedfdb, 0xffd8dad6, 0xffc8cbc6},
    {0xff191a1c, 0xfff7f7f5, 0xffadaeaf, 0xff292b2f, 0xff36383d, 0xff482f25, 0xffff743a, 0xffff985f,
     0xff111214, 0xff414348, 0xff50535a}};
typedef struct {
    void *window;
    Calc calc;
    AuiMotion theme;
    int64_t last, next;
    int moving;
    uint32_t *layer;
    size_t capacity;
    AuiRect rect[TARGETS + 1]; /* caption_layout reserves four slots */
    int hover, down, focus, key, header, decor, dark, trace, dirty;
} App;

static int smaller(int a, int b) {
    return a < b ? a : b;
}
static int larger(int a, int b) {
    return a > b ? a : b;
}
static int scale(int value, int unit) {
    return (value * unit + 60) / 120;
}

static void text(const AuiSurface *s, AuiRect r, const char *str, int px, int weight, uint32_t ink,
                 int align) {
    if (!*str || r.w <= 0 || r.h <= 0)
        return;
    AuiFont f = {"Adwaita Sans, Sans", larger(1, px), weight, ink, align};
    AuiRect size;
    if (aui_text_measure(str, &f, &size) && size.w > r.w)
        f.size = larger(1, f.size * (r.w - 1) / size.w);
    aui_label(s, &r, str, &f);
}

/* Group only the integer part. Keep the model independent of presentation. */
static void number(const Calc *calc, char out[128]) {
    char raw[64];
    calc_display(calc, raw, sizeof raw);
    const char *p = raw;
    if (*p == '-') {
        memcpy(out, "−", 3);
        out += 3;
        p++;
    }
    size_t digits = strspn(p, "0123456789");
    if (!strpbrk(p, "Ee")) {
        while (digits) {
            *out++ = *p++;
            if (--digits && digits % 3 == 0)
                *out++ = ',';
        }
    }
    strcpy(out, p);
}

static void paint(App *a, AuiSurface *s, int dark) {
    int w = s->width, h = s->height;
    int dpi = aui_window_scale(a->window);
    int u = larger(1, smaller(smaller(w * 120 / 320, h * 120 / 480), dpi * 3 / 2));
    u = smaller(u, larger(dpi, smaller(w * 120 / 388, h * 120 / 580)));
#define U(n) scale(n, u)
    const Palette *p = &palettes[dark];
    aui_round(s, &(AuiRect){0, 0, w, h}, 0, p->paper);
    memset(a->rect, 0, sizeof a->rect);
    if (w < 60 || h < 90)
        return;
    int pad = U(20), gap = U(10), top = U(172);
    int width = smaller(w - 2 * pad, U(490)), x = (w - width) / 2;
    int height = smaller(h - top - pad, U(470));
    top += (h - top - pad - height) / 2;
    a->header = U(48);
    a->decor = aui_window_decoration(a->window, AUI_DECOR_QUERY);
    int client = (a->decor & AUI_DECOR_DRAW) != 0;
    if (client)
        aui_caption_layout(&(AuiCaption){w - U(7), U(6), U(36), U(36), 0, 0}, a->rect + CLOSE);
    a->rect[THEME] = (AuiRect){w - U(client ? 163 : 50), U(6), U(36), U(36)};
    for (int i = 0; i < 4; i++) {
        AuiRect tile = {pad + (i % 2) * U(10), U(15) + (i / 2) * U(10), U(8), U(8)};
        aui_round(s, &tile, U(2), i == 3 ? p->ink : p->accent);
    }
    text(s, (AuiRect){pad + U(28), 0, U(100), a->header}, "计算器", U(15), 600, p->ink, 0);
    for (int i = THEME; i < TARGETS; i++) {
        AuiRect r = a->rect[i];
        if (!r.w)
            continue;
        int hot = a->hover == i;
        if (hot)
            aui_round(s, &r, U(10), i == CLOSE ? 0xffd54039 : p->fn);
        uint32_t ink = hot && i == CLOSE ? 0xffffffff : p->ink;
        if (i == THEME)
            text(s, r, dark ? "☀" : "◐", U(20), 500, ink, AUI_LABEL_CENTER);
        else {
            if (i == ZOOM && (a->decor & AUI_DECOR_MAXIMIZED)) {
                r.x += U(2);
                r.y -= U(2);
                aui_caption_icon(s, &r, 2, ink);
                r.x -= U(4);
                r.y += U(4);
            }
            aui_caption_icon(s, &r, i - CLOSE + 1, ink);
        }
    }
    char display[128], history[192];
    calc_history(&a->calc, history, sizeof history);
    number(&a->calc, display);
    text(s, (AuiRect){x + U(4), top - U(116), width - U(8), U(28)}, history, U(20), 450, p->muted,
         AUI_LABEL_RIGHT);
    text(s, (AuiRect){x + U(4), top - U(94), width - U(8), U(86)}, display, U(62), 550, p->ink,
         AUI_LABEL_RIGHT);
    AuiGrid grid = {{x, top, width, height}, 4, 5, gap};
    for (int i = 0; i < KEYS; i++) {
        AuiRect r;
        if (!aui_grid_cell(&grid, i, &r))
            continue;
        a->rect[i] = r;
        int op = i % 4 == 3, eq = i == 19;
        int pressed = (a->down == i && a->hover == i) || a->key == i;
        int rounded = smaller(U(19), r.h / 2);
        uint32_t face = eq ? p->accent : op ? p->op : i < 3 ? p->fn : p->num;
        uint32_t ink = eq ? 0xffffffff : op ? p->op_ink : p->ink;
        if (a->focus == i) {
            int b = larger(1, U(3));
            aui_round(s, &(AuiRect){r.x - b, r.y - b, r.w + 2 * b, r.h + 2 * b}, rounded + b,
                      p->accent);
        }
        if (pressed) {
            face = op ? 0xffc94612 : p->down;
            if (op)
                ink = 0xffffffff;
        } else if (a->hover == i)
            face = op ? (eq ? 0xffea5016 : (dark ? 0xff633c2b : 0xffffc49e)) : p->hover;
        if (!pressed) {
            aui_round(s, &r, rounded, p->edge);
            r.h -= larger(1, U(1));
        } else
            r.y += U(1);
        aui_round(s, &r, rounded, face);
        int font = i == 0 ? 21 : i == 1 ? 23 : op ? 34 : 27;
        text(s, r, labels[i], U(font), i < 3 || eq ? 600 : 500, ink, AUI_LABEL_CENTER);
    }
#undef U
}

enum { DURATION = 320, PERIOD = 16 };

static int64_t now_ms(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (int64_t)ts.tv_sec * 1000 + ts.tv_nsec / 1000000;
}

/* A circular reveal centred on the theme button. Redraw both palettes using
 * the live model so input and resizes during the transition never go stale.
 * The extra layer exists only while the circle is moving. */
static void frame(App *a, AuiSurface *s) {
    if (a->moving) {
        int64_t now = now_ms();
        unsigned dt = now - a->last > DURATION ? DURATION : (unsigned)(now - a->last);
        a->last = now;
        a->next = now + PERIOD;
        a->moving = aui_animate(&a->theme, 1000 * a->dark, dt, DURATION);
    }
    size_t pixels = (size_t)s->width * s->height;
    if (a->moving && pixels > a->capacity) {
        uint32_t *layer = realloc(a->layer, pixels * sizeof *layer);
        if (layer) {
            a->layer = layer;
            a->capacity = pixels;
        } else {
            aui_animate(&a->theme, 1000 * a->dark, 0, 0);
            a->moving = 0;
        }
    }
    if (!a->moving) {
        free(a->layer);
        a->layer = NULL;
        a->capacity = 0;
        paint(a, s, a->dark);
        return;
    }
    paint(a, s, 0);
    AuiSurface layer = {a->layer, s->width, s->height, s->width};
    paint(a, &layer, 1);
    AuiRect button = a->rect[THEME];
    int x = button.x + button.w / 2, y = button.y + button.h / 2;
    double radius =
        hypot(larger(x, s->width - x), larger(y, s->height - y)) * a->theme.value / 1000.;
    for (int row = 0; row < s->height; row++) {
        int dy = row - y;
        double span = radius * radius - (double)dy * dy;
        if (span <= 0)
            continue;
        int half = (int)sqrt(span);
        int left = larger(0, x - half), right = smaller(s->width, x + half + 1);
        if (left < right)
            memcpy(s->pixels + (size_t)row * s->stride + left,
                   layer.pixels + (size_t)row * layer.stride + left,
                   (size_t)(right - left) * sizeof *s->pixels);
    }
}

static void apply(App *a, int i) {
    if (i == THEME) {
        a->dark = !a->dark;
        a->last = a->next = now_ms();
        a->moving = aui_animate(&a->theme, 1000 * a->dark, 0, DURATION);
        a->dirty = 1;
        return;
    }
    if (i < 0 || i >= KEYS)
        return;
    calc_key(&a->calc, actions[i]);
    if (a->trace) {
        char raw[64];
        calc_display(&a->calc, raw, sizeof raw);
        printf("DISPLAY [%s]\n", raw);
    }
}

static void keyboard(App *a, AuiWindowEvent e) {
    if (!e.value) {
        a->key = -1;
        return;
    }
    if (e.modifiers & 12)
        return;
    int ch = e.unicode < 128 ? (int)e.unicode : 0;
    switch (e.code) {
    case 0xff09:
    case 0xfe20:
        a->focus = (a->focus < 0 ? (e.modifiers & 1 ? KEYS - 1 : 0)
                                 : (a->focus + (e.modifiers & 1 ? KEYS - 1 : 1)) % KEYS);
        return;
    case 0xff51:
    case 0xff52:
    case 0xff53:
    case 0xff54:
        a->focus =
            a->focus < 0 ? 0 : (a->focus + KEYS + (int[]){-1, -4, 1, 4}[e.code - 0xff51]) % KEYS;
        return;
    case 0x20:
        if (a->focus >= 0 && e.value == AUI_KEY_PRESS)
            apply(a, a->focus);
        return;
    case 0xff1b:
    case 0xffff:
        ch = 'C';
        break;
    case 0xff08:
        ch = 'B';
        break;
    case 0xff0d:
    case 0xff8d:
        ch = '=';
        break;
    case 'T':
    case 't':
        if (e.value == AUI_KEY_PRESS)
            apply(a, THEME);
        return;
    case 0xffc6:
        ch = '~';
        break; /* F9 */
    case 'x':
    case 'X':
        ch = '*';
        break;
    case 'c':
        ch = 'C';
        break;
    case ',':
    case 0xffae:
        ch = '.';
        break;
    }
    const char *key = ch ? strchr(actions, ch) : NULL;
    if (!key || (e.value == AUI_KEY_REPEAT && ch != 'B'))
        return;
    a->focus = -1;
    a->key = (int)(key - actions);
    apply(a, a->key);
}

static int event(App *a, AuiWindowEvent e) {
    int i;
    switch (e.kind) {
    case AUI_WIN_CLOSE:
        return 0;
    case AUI_WIN_RESIZE:
        a->down = -1;
        break;
    case AUI_WIN_KEY:
        keyboard(a, e);
        break;
    case AUI_WIN_MOTION:
    case AUI_WIN_BUTTON:
        i = aui_hit(a->rect, TARGETS, e.x, e.y) - 1;
        if (e.kind == AUI_WIN_MOTION && a->hover == i)
            return 1;
        a->hover = i;
        if (e.kind == AUI_WIN_MOTION || e.code != 0x110)
            break;
        if (e.value) {
            a->focus = -1;
            a->down = i;
            if (i < 0 && e.y < a->header && (a->decor & AUI_DECOR_DRAW))
                aui_window_action(a->window, AUI_WIN_MOVE, 0);
        } else {
            if (i >= 0 && a->down == i) {
                if (i == CLOSE)
                    return 0;
                if (i == MINIMIZE)
                    aui_window_action(a->window, AUI_WIN_MINIMIZE, 0);
                else if (i == ZOOM)
                    aui_window_action(
                        a->window,
                        (a->decor & AUI_DECOR_MAXIMIZED) ? AUI_WIN_RESTORE : AUI_WIN_MAXIMIZE, 0);
                else
                    apply(a, i);
            }
            a->down = -1;
        }
        break;
    case AUI_WIN_BLUR:
    case AUI_WIN_RESET:
    case AUI_WIN_LEAVE:
        a->key = a->down = a->hover = -1;
        break;
    default:
        return 1;
    }
    a->dirty = 1;
    return 1;
}

int main(int argc, char **argv) {
    App app = {.hover = -1, .down = -1, .focus = -1, .key = -1, .dirty = 1};
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--dark"))
            app.dark = 1;
        else if (!strcmp(argv[i], "--trace"))
            app.trace = 1;
        else {
            fprintf(stderr, "usage: %s [--dark] [--trace]\n", argv[0]);
            return 2;
        }
    }
    if (app.trace)
        setvbuf(stdout, NULL, _IOLBF, 0);
    app.window = aui_window_create("计算器", "org.auilib.Calculator", 388, 580);
    if (!app.window) {
        fputs("Cannot open Wayland window.\n", stderr);
        return 1;
    }
    /* niri with prefer-no-csd advertises server decorations without a
     * title bar. Explicitly negotiate our own controls before painting. */
    aui_window_decoration(app.window, aui_manifest()->handoff_window_controls ? AUI_DECOR_HANDOFF
                                                                              : AUI_DECOR_CLIENT);
    aui_animate(&app.theme, 1000 * app.dark, 0, 0);
    int rc = 0;
    for (;;) {
        if (app.moving && now_ms() >= app.next)
            app.dirty = 1;
        if (app.dirty) {
            AuiSurface s;
            int ready = aui_window_begin(app.window, &s);
            if (ready < 0) {
                rc = 1;
                break;
            }
            if (ready) {
                frame(&app, &s);
                if (app.trace)
                    printf("FRAME w=%d h=%d decor=%d controls=%d theme=%d animation=%d\n", s.width,
                           s.height, app.decor, app.rect[CLOSE].w ? 3 : 0, app.theme.value,
                           app.moving);
                if (!aui_window_present(app.window)) {
                    rc = 1;
                    break;
                }
                app.dirty = 0;
            }
        }
        AuiWindowEvent e;
        /* With no free buffer wait for READY. When idle there is no timer. */
        int timeout = -1;
        if (app.moving && !app.dirty) {
            int64_t wait = app.next - now_ms();
            timeout = wait > 0 ? (int)wait : 0;
        }
        int n = aui_window_poll(app.window, &e, timeout);
        if (n < 0) {
            rc = 1;
            break;
        }
        if (n && !event(&app, e))
            break;
    }
    free(app.layer);
    aui_window_destroy(app.window);
    return rc;
}
