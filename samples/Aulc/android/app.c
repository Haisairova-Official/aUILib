/* Aulc for Android. NativeActivity and drawing are selected assembly adapters. */
#include "aui_android_host.h"
#include "aui_android_label.h"
#include "aui_widgets.h"
#include "programmer.h"
#include "formula.h"
#include <stdlib.h>

enum { MODE = 40, THEME, STEPS, PREV, NEXT, COUNT };
typedef struct {
    Formula f;
    Program p;
    int prog, dark, inv;
} Model;
typedef struct {
    Model m;
    AuiRect r[COUNT];
    AuiAndroidContent area;
    int down, id;
} App;
static const char *const faces[] = {"sin", "cos", "tan", "√",   "π", "ln",  "log", "xʸ", "!",
                                    "e",   "AC",  "⌫",   "(",   ")", "÷",   "7",   "8",  "9",
                                    "%",   "×",   "4",   "5",   "6", "Ans", "−",   "1",  "2",
                                    "3",   ".",   "+",   "INV", "0", "DEG", "↑",   "="};
static const char *const token[] = {"sin(", "cos(", "tan(", "sqrt(", "pi", "ln(", "log(", "^", "!",
                                    "e",    "",     "",     "(",     ")",  "/",   "7",    "8", "9",
                                    "%",    "*",    "4",    "5",     "6",  "ans", "-",    "1", "2",
                                    "3",    ".",    "+",    "",      "0",  "",    "",     ""};
static const char *const inverse[] = {"asin(", "acos(", "atan(", "cbrt(", "abs(", "exp(", " mod "};
static const char *const bits[] = {"HEX", "DEC", "OCT", "BIN", "位宽", "A",   "B", "C", "D",
                                   "E",   "AC",  "⌫",   "AND", "OR",   "F",   "7", "8", "9",
                                   "XOR", "÷",   "4",   "5",   "6",    "NOT", "×", "1", "2",
                                   "3",   "≪",   "−",   "0",   "mod",  "≫",   "+", "="};
static const int codes[] = {PROG_HEX, PROG_DEC,   PROG_OCT,  PROG_BIN, 0,   'A', 'B', 'C', 'D',
                            'E',      PROG_CLEAR, PROG_BACK, '&',      '|', 'F', '7', '8', '9',
                            '^',      '/',        '4',       '5',      '6', '~', '*', '1', '2',
                            '3',      '<',        '-',       '0',      '%', '>', '+', '='};
static int min(int x, int y) { return x < y ? x : y; }
static void act(App *a, int i) {
    Model *m = &a->m;
    Formula *f = &m->f;
    if (i == THEME)
        m->dark ^= 1;
    else if (i == MODE)
        m->prog ^= 1;
    else if (i == STEPS)
        f->steps ^= 1;
    else if (i == PREV || i == NEXT)
        formula_page(f, i == PREV ? -ROWS : ROWS);
    else if (i >= 0 && i < 35) {
        if (m->prog) {
            int w = prog_width(&m->p);
            prog_key(&m->p, i == 4 ? (w == 64   ? PROG_8
                                      : w == 8  ? PROG_16
                                      : w == 16 ? PROG_32
                                                : PROG_64)
                                   : codes[i]);
        } else if (i == 30)
            m->inv ^= 1;
        else
            formula_action(f,
                           i == 10   ? 'C'
                           : i == 11 ? 'B'
                           : i == 32 ? 'R'
                           : i == 33 ? 0xff52
                           : i == 34 ? '='
                                     : 0,
                           i < 7 && m->inv ? inverse[i] : token[i], 0);
    }
}
static void label(void *activity, const AuiSurface *s, AuiRect r, const char *t, int sz,
                  unsigned color, int align) {
    int n = 0;
    for (const unsigned char *p = (const unsigned char *)t; *p; p++)
        if ((*p & 192) != 128)
            n++;
    if (n)
        sz = min(sz, r.w * 10 / (n * 7 + 1));
    if (sz > 0 && n)
        aui_android_label(activity, s, &r, t, &(AuiFont){NULL, sz, 500, color, align});
}
static void draw(void *activity, App *a, const AuiSurface *s) {
    Model *m = &a->m;
    Formula *f = &m->f;
    Program *p = &m->p;
    int w = s->width, h = s->height, u = min(w * 100 / 360, h * 100 / 565);
    if (u < 10)
        return;
#define V(x) ((x) * u / 100)
    unsigned paper = m->dark ? 0xff18191b : 0xfff4f4f2, ink = m->dark ? 0xfffafafa : 0xff202123;
    unsigned pad = m->dark ? 0xff292b2f : 0xffffffff, fn = m->dark ? 0xff383a3e : 0xffe5e6e3;
    unsigned tint = m->dark ? 0xff512d21 : 0xffffe3d2, accent = m->dark ? 0xffff985f : 0xffbd420c;
    int top = a->area.top, bottom = h - a->area.bottom;
    if (top < V(32) || top > h / 4)
        top = V(32);
    if (bottom < V(28) || bottom > h / 4)
        bottom = V(28);
    int x = V(14), span = w - 2 * x, start = top + (h - top - bottom) * 30 / 100;
    memset(a->r, 0, sizeof a->r);
    aui_round(s, &(AuiRect){0, 0, w, h}, 0, paper);
    label(activity, s, (AuiRect){x, top, V(70), V(38)}, "Aulc", V(23), ink, 0);
    a->r[MODE] = (AuiRect){w - x - V(210), top, V(95), V(38)};
    a->r[THEME] = (AuiRect){w - x - V(42), top, V(42), V(38)};
    if (!m->prog)
        a->r[STEPS] = (AuiRect){w - x - V(109), top, V(61), V(38)};
    for (int i = MODE; i <= STEPS; i++)
        if (a->r[i].w) {
            aui_round(s, &a->r[i], V(18), i == MODE ? tint : fn);
            label(activity, s, a->r[i],
                  i == MODE    ? (m->prog ? "科学计算" : "程序员")
                  : i == THEME ? (m->dark ? "☀" : "◐")
                  : f->steps   ? "键盘"
                               : "步骤",
                  V(15), i == MODE ? accent : ink, 1);
        }
    int y = top + V(43), dh = start - y - V(5);
    char tmp[128];
    if (m->prog) {
        for (int j = 0; j < 4; j++) {
            int base = (int[]){16, 10, 8, 2}[j];
            prog_format(p, base, tmp, sizeof tmp);
            AuiRect r = {x, y + dh * j / 4, span, dh / 4};
            unsigned c = base == prog_base(p) ? accent : ink;
            label(activity, s, r, bits[j], V(13), c, 0);
            r.x += V(43);
            r.w -= V(43);
            label(activity, s, r, tmp, V(19), c, 2);
        }
    } else {
        size_t len = strlen(f->edit.input);
        const char *str = f->edit.input + (len > 30 ? len - 30 : 0);
        label(activity, s, (AuiRect){x, y, span, dh / 3}, f->overflow ? "算式过长" : str, V(22),
              accent, 2);
        label(activity, s, (AuiRect){x, y + dh / 3, span, dh * 2 / 3}, f->output,
              min(V(53), dh / 2), ink, 2);
    }
    int height = h - start - bottom;
    if (!m->prog && f->steps) {
        int row = height / (ROWS + 1);
        if (!f->lines)
            label(activity, s, (AuiRect){x, start, span, row}, "输入完整算式后查看步骤", V(17), ink,
                  1);
        for (int j = 0; j < ROWS && j + f->first < f->lines; j++) {
            AuiRect r = {x, start + j * row, span, row - V(5)};
            aui_round(s, &r, V(14), pad);
            snprintf(tmp, sizeof tmp, "%d", f->first + j + 1);
            label(activity, s, (AuiRect){r.x, r.y, V(42), r.h}, tmp, V(16), accent, 1);
            r.x += V(44);
            r.w -= V(55);
            label(activity, s, r, f->row[j], V(19), ink, 0);
        }
        for (int j = 0; j < 2; j++) {
            AuiRect r = {x + j * span / 2, start + row * ROWS, span / 2 - V(4), row - V(4)};
            if (j ? f->first + ROWS < f->lines : f->first > 0) {
                a->r[PREV + j] = r;
                aui_round(s, &r, V(12), fn);
                label(activity, s, r, j ? "下一页" : "上一页", V(15), ink, 1);
            }
        }
        return;
    }
    AuiGrid g = {{x, start, span, height}, 5, 7, V(7)};
    for (int i = 0; i < 35; i++) {
        AuiRect r;
        if (!aui_grid_cell(&g, i, &r))
            continue;
        int op = i % 5 == 4 && i >= 14, disabled = 0;
        const char *t = m->prog ? bits[i] : faces[i];
        if (m->prog) {
            if (i == 4) {
                snprintf(tmp, sizeof tmp, "%d bit", prog_width(p));
                t = tmp;
            }
            if (i < 4)
                op = prog_base(p) == (int[]){16, 10, 8, 2}[i];
            if ((codes[i] >= 'A' && codes[i] <= 'F' && prog_base(p) != 16) ||
                (codes[i] >= '0' && codes[i] <= '9' && codes[i] - '0' >= prog_base(p)))
                disabled = 1;
        } else if (i == 32)
            t = f->edit.radians ? "RAD" : "DEG";
        else if (i < 7 && m->inv)
            t = (const char *[]){"asin", "acos", "atan", "∛", "abs", "exp", "mod"}[i];
        else if (i == 30 && m->inv)
            op = 1;
        if (!disabled)
            a->r[i] = r;
        unsigned bg = i == 34                                      ? 0xfff56326
                      : op                                         ? tint
                      : i < 15 || i % 5 == 3 || i == 30 || i == 32 ? fn
                                                                   : pad;
        if (i == a->down)
            bg = 0xffed8c5f;
        aui_round(s, &r, min(V(17), r.h / 2), disabled ? paper : bg);
        label(activity, s, r, t,
              min(V(strlen(t) > 2 ? 16
                    : i < 15      ? 19
                                  : 25),
                  r.h * 3 / 5),
              disabled  ? 0xff909090
              : i == 34 ? 0xffffffff
              : op      ? accent
                        : ink,
              1);
    }
}
intptr_t aui_android_event(void *activity, int event, void *data, size_t bytes) {
    App *a = aui_android_data(activity);
    if (event == AUI_ANDROID_CREATE) {
        a = calloc(1, sizeof *a);
        if (!a)
            return 0;
        a->id = a->down = -1;
        preview(&a->m.f, 0);
        if (data && bytes == sizeof(Model))
            memcpy(&a->m, data, bytes);
        aui_android_set_data(activity, a);
        return 0;
    }
    if (!a)
        return 0;
    switch (event) {
    case AUI_ANDROID_DRAW:
        draw(activity, a, data);
        break;
    case AUI_ANDROID_CONTENT:
        if (data)
            a->area = *(AuiAndroidContent *)data;
        break;
    case AUI_ANDROID_TOUCH: {
        AuiTouchEvent *e = data;
        int i = aui_hit(a->r, COUNT, e->x, e->y) - 1;
        if (e->kind == AUI_TOUCH_DOWN && a->id < 0) {
            a->id = e->id;
            a->down = i;
        } else if (e->kind == AUI_TOUCH_UP && a->id == e->id) {
            if (i >= 0 && a->down == i)
                act(a, i);
            a->id = a->down = -1;
        } else if (e->kind == AUI_TOUCH_CANCEL_ALL ||
                   (e->id == a->id && e->kind == AUI_TOUCH_CANCEL))
            a->id = a->down = -1;
        else
            return AUI_ANDROID_HANDLED;
        return AUI_ANDROID_HANDLED | AUI_ANDROID_REDRAW;
    }
    case AUI_ANDROID_BACK:
        if (!a->m.prog && a->m.f.steps) {
            a->m.f.steps = 0;
            aui_android_draw(activity);
            return AUI_ANDROID_HANDLED;
        }
        break;
    case AUI_ANDROID_SAVE: {
        Model *m = malloc(sizeof *m);
        if (!m)
            return 0;
        *m = a->m;
        *(size_t *)data = sizeof *m;
        return (intptr_t)m;
    }
    case AUI_ANDROID_BLUR:
    case AUI_ANDROID_PAUSE:
    case AUI_ANDROID_WINDOW_LOST:
        a->id = a->down = -1;
        break;
    case AUI_ANDROID_DESTROY:
        aui_android_set_data(activity, NULL);
        free(a);
        break;
    }
    return 0;
}
