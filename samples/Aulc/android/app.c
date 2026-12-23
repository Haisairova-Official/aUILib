/* Aulc · touch scientific calculator. No Java UI or bundled fonts. */
#include "aui_android_host.h"
#include "aui_android_label.h"
#include "aui_widgets.h"
#include "programmer.h"
#include "editor.h"
#include <stdlib.h>

static int min(int x, int y) {
    return x < y ? x : y;
}
static void label(void *activity, const AuiSurface *s, const AuiRect *r, const char *t, int sz,
                  unsigned ink, int align) {
    int n = 0;
    for (const unsigned char *p = (const unsigned char *)t; *p; p++)
        if ((*p & 192) != 128)
            n += *p >= 228 ? 10 : 6;
    if (n)
        sz = min(sz, min(r->h * 4 / 5, r->w * 10 / n));
    if (sz > 0 && n)
        aui_android_label(activity, s, r, t,
                          &(AuiFont){NULL, sz, align & 4 ? 700 : 500, ink, align & 3});
}
#include "lcd.h"
#include "mathview.h"
#include "tools.h"
#include "plot.h"

typedef struct {
    Model m;
    AuiRect r[COUNT];
    AuiAndroidContent area;
    int down, id;
    Cell cells[513], result[80];
} App;
static const char bits[][7] = {"HEX", "DEC", "OCT", "BIN", "位宽", "A",   "B", "C", "D",
                               "E",   "AC",  "⌫",   "AND", "OR",   "F",   "7", "8", "9",
                               "XOR", "÷",   "4",   "5",   "6",    "NOT", "×", "1", "2",
                               "3",   "≪",   "−",   "0",   "mod",  "≫",   "+", "="};
static const int codes[] = {PROG_HEX, PROG_DEC,   PROG_OCT,  PROG_BIN, 0,   'A', 'B', 'C', 'D',
                            'E',      PROG_CLEAR, PROG_BACK, '&',      '|', 'F', '7', '8', '9',
                            '^',      '/',        '4',       '5',      '6', '~', '*', '1', '2',
                            '3',      '<',        '-',       '0',      '%', '>', '+', '='};
static void act(App *a, int i) {
    Model *m = &a->m;
    Formula *f = &m->f;
    if (m->binding && (i == MODE || i == STEPS)) {
        finish_bind(m, 0);
        if (i == STEPS)
            return;
    }
    if (i == THEME)
        m->dark ^= 1;
    else if (i == MODE || (i >= CALC && i <= AUX7) ||
             (!m->prog && (function_mode(m) || m->mode == STAT) &&
              (i == EQUAL || i == STEPS || (i >= EQ_SIGN && i <= SOLVE)))) {
        tool_key(m, i == STEPS && m->panel ? AUX5 : i);
        m->shift = 0;
    } else if (i == STEPS) {
        f->steps ^= 1;
        m->shift = 0;
    } else if (i == PREV || i == NEXT)
        formula_page(f, i == PREV ? -ROWS : ROWS);
    else if (m->prog) {
        if (i < 0 || i >= 35)
            return;
        int w = prog_width(&m->p);
        prog_key(&m->p, i == 4 ? (w == 64   ? PROG_8
                                  : w == 8  ? PROG_16
                                  : w == 16 ? PROG_32
                                            : PROG_64)
                               : codes[i]);
    } else if (i >= 0 && (i <= EQUAL || i == UNIT || i == RESULT || (i >= VAR_X && i <= SOLVE)))
        edit_key(m, i == EQUAL && m->mode == EQN ? SOLVE : i);
}

static AuiRect inset(AuiRect r, int g) {
    return (AuiRect){r.x + g, r.y + g, r.w - 2 * g, r.h - 2 * g};
}

static void draw(void *activity, App *a, const AuiSurface *s) {
    Model *m = &a->m;
    Formula *f = &m->f;
    Program *p = &m->p;
    int decimal = m->decimal || m->once;
    int offer = can_bind(m);
    int w = s->width, h = s->height, land = w > h * 5 / 4;
    int u = min(w * 100 / (land ? 700 : 360), h * 100 / (land ? 360 : 584));
    int scale[144];
    for (int j = 0; j < 144; j++)
        scale[j] = j * u / 100;
#define V(x) scale[(x)]
#define text(r, t, z, c, al) label(activity, s, &(r), t, z, c, al)
#define box(r, z, c) aui_round(s, &(r), z, c)
    static const unsigned palette[2][18] = {
        {0xffe1e6ed, 0xff19293e, 0xffbcc6d3, 0xfffdfefe, 0xffcdd7e4, 0xffb9ccdf, 0xff006b61,
         0xff915306, 0xffffe1a8, 0xffc5d1af, 0xff192b20, 0xff40553c, 0xffa5b696, 0xffffdbd0,
         0xffa32e22, 0xff526059, 0xff88977d, 0xffb0c19c},
        {0xff141b24, 0xffe9f0fa, 0xff0b1017, 0xff364355, 0xff263140, 0xff2d445c, 0xff72e2c5,
         0xffffca76, 0xff573f20, 0xff17332f, 0xffc6f7d0, 0xff99cdab, 0xff36564b, 0xff61352f,
         0xffffb8a4, 0xff050b0c, 0xff0e221e, 0xff29483e},
    };
    static const unsigned curves[][3] = {{0xff00564d, 0xff9d3822, 0xff4c3686},
                                         {0xff7af6d4, 0xffffb268, 0xffcfadff}};
    const unsigned *inks = curves[!!m->dark];
    Curves g = {0};
    double step = ldexp(1., m->zoom), cx = step * m->cursor, cy = step * m->vertical;
    double values[3][2];
    int counts[3];
    if (function_mode(m) && m->panel) {
        if (split_curves(&g, f))
            return;
        for (int i = 0; i < g.n; i++)
            counts[i] = ordinate(&g.row[i], cx, cy, step, values[i]);
    }
    const unsigned *colors = palette[!!m->dark];
    unsigned body = colors[0], ink = colors[1];
    unsigned base = colors[2], pad = colors[3], fn = colors[4];
    unsigned special = colors[5], green = colors[6];
    unsigned shift = colors[7], shiftPad = colors[8];
    unsigned lcd = colors[9], black = colors[10], dim = colors[11];
    unsigned line = colors[12], action = colors[13], red = colors[14];
    memset(a->r, 0, sizeof a->r);
    AuiRect screen = {0, 0, w, h};
    box(screen, 0, body);
    if (u < 12)
        return;
    int top = a->area.top, bottom = h - a->area.bottom;
    if (top < V(29) || top > h / 4)
        top = V(29);
    if (bottom < V(23) || bottom > h / 4)
        bottom = V(23);
    int gap = V(10), left = gap, edge = w - gap;
    if (land && a->area.left > 0 && a->area.left < w / 5)
        left += a->area.left;
    if (land && a->area.right < w && a->area.right > w * 4 / 5)
        edge = a->area.right - gap;
    int sw = land ? (edge - left) * 44 / 100 : edge - left;
    int head = V(43), y = top + head + V(3), free = h - top - bottom;
    int dh = land ? h - bottom - y : free * 30 / 100;
    int x = left + V(5);
    AuiRect title = {x, top, sw / 3, head};
    text(title, "Aulc", V(25), ink, 4);
    title.x += V(66);
    title.w = V(70);
    text(title, "1.3.1", V(13), green, 4);
    a->r[MODE] = (AuiRect){left + sw - V(143), top, V(101), head};
    a->r[THEME] = (AuiRect){left + sw - V(40), top, V(40), head};
    for (int i = MODE; i <= THEME; i++) {
        AuiRect r = inset(a->r[i], V(4));
        box(r, r.h / 2, a->down == i ? special : fn);
        text(r, i == MODE ? (m->menu ? "返回" : "模式  ▾") : "◑", i == MODE ? V(15) : V(20), ink,
             1);
    }
    AuiRect bezel = {left, y, sw, dh};
    box(bezel, V(10), colors[15]);
    AuiRect display = inset(bezel, max(1, V(3)));
    box(display, V(7), colors[16]);
    display = inset(display, max(1, V(2)));
    box(display, V(5), lcd);
    int pitch = max(2, V(3));
    for (int b = display.y + pitch; b < display.y + display.h - pitch; b += pitch)
        for (int j = display.x + pitch; j < display.x + display.w - pitch; j += pitch)
            s->pixels[b * s->stride + j] = colors[17];
    int margin = V(15);
    x = left + margin;
    int span = sw - 2 * margin;
    char tmp[140];
    if (m->prog) {
        for (int j = 0; j < 4; j++) {
            int b = (int[]){16, 10, 8, 2}[j];
            prog_format(p, b, tmp, sizeof tmp);
            int lineH = (dh - V(12)) / 4;
            AuiRect r = {x, y + V(6) + j * lineH, span, lineH};
            unsigned color = b == prog_base(p) ? green : dim;
            text(r, bits[j], V(14), color, 4);
            r.x += V(43);
            r.w -= V(43);
            if (strlen(tmp) > 32) {
                r.h /= 2;
                char *end = tmp + strlen(tmp) - 32;
                char tail[33];
                strcpy(tail, end);
                *end = 0;
                text(r, tmp, V(15), color, 2);
                r.y += r.h;
                text(r, tail, V(15), color, 2);
            } else
                text(r, tmp, V(23), color, 2);
        }
    } else {
        int status = min(V(37), dh / 4);
        a->r[UNIT] = (AuiRect){x, y + V(2), V(62), status};
        a->r[STEPS] = (AuiRect){x + span - V(59), y + V(2), V(59), status};
        for (int j = 0; j < 2; j++) {
            int i = j ? STEPS : UNIT;
            AuiRect r = inset(a->r[i], V(4));

            text(r,
                 i == UNIT ? (f->edit.radians ? "RAD" : "DEG")
                           : (m->binding             ? "取消"
                              : f->steps || m->panel ? "键盘"
                              : m->mode == STAT      ? "统计"
                              : function_mode(m)     ? (m->mode == GRAPH ? "绘图" : "列表")
                              : (f->equation || m->mode == EQN) ? "变量"
                                                                : "步骤"),
                 V(14), black, 5);
        }
        AuiRect info = {x + V(68), y + V(2), span - V(128), status};
        if (m->binding)
            snprintf(tmp, sizeof tmp, "代入   %c =", m->binding);
        else if (offer && f->error == EQ_MANY)
            strcpy(tmp, "无穷多解 · 选变量代入");
        else if (offer)
            strcpy(tmp, "EQN    变量代入");
        else if (f->recall)
            snprintf(tmp, sizeof tmp, "历史  %d / %d", f->recall, f->count);
        else if (m->mode == STAT)
            snprintf(tmp, sizeof tmp, "STAT    n = %d / 128", m->n);
        else if (function_mode(m))
            strcpy(tmp, m->mode == TABLE ? "TABLE" : "GRAPH   X Y");
        else if (f->equation || m->mode == EQN)
            strcpy(tmp, "EQN    X  Y  Z");
        else
            strcpy(tmp, decimal ? "DEC" : "MATH");
        text(info, m->shift ? "SHIFT" : tmp, V(13), black, 4);
        AuiRect divider = {x, y + status + V(5), span, max(1, V(1))};
        box(divider, 0, line);
        int start = divider.y + V(4), ht = y + dh - V(6) - start;
        AuiRect input = {x, start, span, ht * (strchr(f->edit.input, ';') ? 67 : 53) / 100};
        AuiRect result = {x, start + input.h, span, ht - input.h};
        a->r[INPUT] = input;
        a->r[RESULT] = result;
        math_view(activity, s, input, a->cells, f->edit.input, f->done || m->panel ? -1 : f->caret,
                  V(30), black, green, 0, function_mode(m) ? inks : NULL);
        if (m->binding && !*f->edit.input) {
            snprintf(tmp, sizeof tmp, "输入 %c 的值，再按「代入」", m->binding);
            text(result, tmp, V(18), dim, 2);
        } else if (offer && f->error == EQ_MANY) {
            if (!digits(s, result, f->output, V(34), black, 0))
                text(result, f->output, V(27), black, 2);
        } else if (offer && f->error == EQ_TYPE) {
            text(result, "选变量代入后再求解", V(18), dim, 2);
        } else if (f->overflow)
            text(result, "算式过长", V(17), red, 2);
        else if (function_mode(m) && m->panel) {
            int size = result.w / (g.n + 1);
            AuiRect part = {x, result.y, size, result.h};
            snprintf(tmp, sizeof tmp, "X=%.8g", cx);
            text(part, tmp, V(18), black, 5);
            for (int i = 0; i < g.n; i++) {
                part.x += size;
                print_y(tmp, counts[i], values[i], g.n > 1 ? 8 : 12);
                text(part, tmp, V(20), inks[i], 5);
            }
        } else if (f->error && (!function_mode(m) || m->graph_error))
            text(result, f->output, V(18), f->error == EXPR_SYNTAX ? dim : red, 2);
        else if (function_mode(m)) {
            text(result,
                 *f->edit.input ? "换行叠加  ·  最多 3 条" : "输入 Y＝f(X) 或含 X、Y 的方程", V(15),
                 dim, 2);
        } else if (f->equation) {
            if (!f->done)
                text(result, "换行联立   ·   SOLVE 求解", V(15), dim, 2);
            else if (!digits(s, result, f->output, V(34), black, 0))
                text(result, f->output, V(27), black, 2);
        } else if (!*f->edit.input && m->mode == STAT) {
            if (m->n)
                snprintf(tmp, sizeof tmp, "x%d = %.12g", m->n, m->data[m->n - 1]);
            else
                strcpy(tmp, "输入数据，按 DATA 添加");
            text(result, tmp, V(21), black, 2);
        } else if (!*f->edit.input && (function_mode(m) || m->mode == EQN)) {
            text(result, function_mode(m) ? "输入 f(X) 后按 =" : "用 ＝ 输入等式，换行联立", V(18),
                 dim, 2);
        } else {
            int sym = !decimal && natural((double)f->result, tmp);
            AuiRect eq = {x, result.y, V(23), result.h};
            if (*f->edit.input)
                text(eq, f->done ? "=" : "≈", V(20), dim, 1);
            result.x += V(26);
            result.w -= V(26);
            if (sym)
                math_view(activity, s, result, a->result, tmp, -1, V(36), black, green, 1, NULL);
            else if (!digits(s, result, f->output, V(42), black, 0))
                text(result, f->output, V(40), black, 2);
        }
    }
    x = land ? left + sw + gap : left;
    int start = land ? top : y + dh + V(7);
    int height = h - bottom - start;
    span = edge - x;
#include "panels.h"
    if (!m->prog && f->steps && (f->equation || m->mode == EQN)) {
        for (int j = 0; j < 3; j++) {
            AuiRect r = {x, start + height * j / 5, span, height / 5};
            snprintf(tmp, sizeof tmp, "%c = %.15Lg", 'X' + j, f->vars[j]);
            text(r, tmp, V(23), ink, 1);
        }
        return;
    }
    if (!m->prog && f->steps) {
        int rh = height / (ROWS + 1);
        for (int j = 0; j < ROWS; j++) {
            AuiRect r = {x, start + j * rh, span, rh - V(4)};
            if (j == 0 && !f->lines)
                text(r, "输入完整算式后查看步骤", V(16), ink, 1);
            if (j + f->first >= f->lines)
                break;
            box(r, V(10), pad);
            snprintf(tmp, sizeof tmp, "%d", f->first + j + 1);
            AuiRect no = {x, r.y, V(38), r.h};
            text(no, tmp, V(14), green, 5);
            r.x += V(40);
            r.w -= V(50);
            text(r, f->row[j], V(18), ink, 0);
        }
        for (int j = 0; j < 2; j++) {
            AuiRect r = {x + j * span / 2, start + rh * ROWS, span / 2 - V(4), rh};
            if (j ? f->first + ROWS < f->lines : f->first > 0) {
                a->r[PREV + j] = r;
                box(r, V(10), fn);
                text(r, j ? "下一页" : "上一页", V(15), ink, 1);
            }
        }
        return;
    }
    int nav = height * 11 / 100, sci = height * 26 / 100;
    for (int i = 0; i < (m->prog ? 35 : SOLVE + 1); i++) {
        if (i > EQUAL && i < VAR_X)
            continue;
        AuiGrid g = {{x, start, span, height}, 5, 7, 0};
        int idx = i, number = 0, op = 0, disabled = 0, cancel = 0, shifted = 0, accent = 0,
            equals = 0;
        const char *t, *alt = NULL;
        if (m->prog) {
            t = bits[i];
            number = i >= 15;
            if (i == 4) {
                snprintf(tmp, sizeof tmp, "%d bit", prog_width(p));
                t = tmp;
            }
            if (i < 4)
                accent = prog_base(p) == (int[]){16, 10, 8, 2}[i];
            if ((codes[i] >= 'A' && codes[i] <= 'F' && prog_base(p) != 16) ||
                (codes[i] >= '0' && codes[i] <= '9' && codes[i] - '0' >= prog_base(p)))
                disabled = 1;
            op = i >= 12 && !(codes[i] >= '0' && codes[i] <= '9');
            cancel = i == 10 || i == 11;
            equals = i == 34;
        } else if (i >= VAR_X) {
            idx -= VAR_X;
            g = (AuiGrid){{x, start + nav, span, nav}, 6, 1, 0};
            static const char math[][7] = {"X",     "Y",     "Z",     "＝",   "换行",
                                           "SOLVE", "STO X", "STO Y", "STO Z"};
            t = math[idx];
            if (m->shift && idx < 3) {
                t = math[6 + idx];
                shifted = 1;
            }
            if (idx >= 3 && function_mode(m)) {
                if (i == SOLVE)
                    t = m->mode == GRAPH ? "绘图" : "求表";
                else if (m->shift)
                    t = i == EQ_SIGN ? "复位" : m->mode == GRAPH ? "列表" : "图形";
                else if (i == EQ_SIGN)
                    t = "=";
            }
            if (idx >= 3 && m->mode == STAT)
                t = (const char *[]){"撤销", "DATA", "统计"}[idx - 3];
            if (offer) {
                static const char bind[][7] = {"代 X", "代 Y", "代 Z", "编辑", "重置", "SOLVE"};
                t = bind[idx];
                disabled = idx < 3 && !strchr(f->edit.input, 'X' + idx);
                shifted = 0;
            } else if (m->binding) {
                if (idx >= 3)
                    t = (const char *[]){"取消", "清空", "代入"}[idx - 3];
                else
                    t = math[idx];
            }
            op = idx < 3 || (function_mode(m) && i == EQ_SIGN);
            accent = i == SOLVE;
        } else {
            if (i < FRACTION)
                g = (AuiGrid){{x, start, span, nav}, 6, 1, 0};
            else if (i < SEVEN) {
                idx -= FRACTION;
                g = (AuiGrid){{x, start + 2 * nav, span, sci}, 6, 2, 0};
            } else {
                idx -= SEVEN;
                g = (AuiGrid){
                    {x, start + 2 * nav + sci + V(4), span, height - 2 * nav - sci - V(4)},
                    5,
                    4,
                    0};
                number = 1;
            }
            t = keys[i];
            if ((i >= FRACTION && i < SEVEN) || (i >= ONE && i <= THREE) || i == FOUR ||
                i == FIVE || (i >= SEVEN && i <= NINE))
                alt = second[i];
            if (m->shift && i <= THREE) {
                t = second[i];
                shifted = i >= FRACTION && i != AC && i != DEL;
                if (alt)
                    alt = keys[i];
            }
            if (i == EQUAL && function_mode(m))
                t = "EXE";
            if (i == EQUAL && m->mode == STAT)
                t = "DATA";
            op = i == TIMES || i == OVER || i == PLUS || i == MINUS;
            cancel = i == DEL || i == AC;
            equals = i == EQUAL;
            accent = i == SHIFT && m->shift;
        }
        AuiRect hit;
        if (!aui_grid_cell(&g, idx, &hit))
            continue;
        if (!disabled)
            a->r[i] = hit;
        AuiRect face = inset(hit, max(1, V(3)));
        int isShift = !m->prog && i == SHIFT;
        unsigned bg = accent    ? (isShift ? 0xffae6204 : 0xff00766b)
                      : equals  ? 0xff007b6d
                      : cancel  ? action
                      : isShift ? shiftPad
                      : op      ? special
                      : number  ? pad
                                : fn;
        unsigned fg = accent || equals     ? 0xffffffff
                      : cancel             ? red
                      : shifted || isShift ? shift
                                           : ink;
        int radius = min(V(number ? 12 : 10), face.h / 3);
        if (i == a->down) {
            bg = 0xff317f80;
            fg = 0xffffffff;
        } else if (!disabled) {
            box(face, radius, base);
            face.h -= max(1, V(2));
        }
        box(face, radius, disabled ? body : bg);
        int z = number ? V(25) : V(18);
        if (alt && (!number || face.h >= V(41))) {
            int ah = face.h * (number ? 29 : 36) / 100;
            AuiRect legend = {face.x, face.y + V(1), face.w, ah};
            text(legend, alt, V(11), i == a->down ? fg : m->shift ? dim : shift, 1);
            face.y += ah;
            face.h -= ah;
        }
        if (cancel || (!op && strlen(t) >= 3))
            z = V(17);
        if (equals)
            z = V(27);
        if (!m->prog && i >= VAR_X && strlen(t) > 3)
            z = V(13);
        if (!m->prog && (m->mode == STAT || function_mode(m)) && i == EQUAL)
            z = V(16);
        if (!m->prog && function_mode(m) && i == EQ_SIGN && !m->shift)
            z = V(26);
        if (!m->prog && i < FRACTION)
            z = V(i == SHIFT || i == FORMAT ? 13 : 21);
        if (!m->prog && i == FRACTION && !m->shift) {
            int hh = face.h / 2, width = min(hh, V(13));
            AuiRect linebox = {face.x + (face.w - width) / 2, face.y + hh, width, max(1, V(1))};
            box(linebox, 0, fg);
            face.h = hh;
            text(face, "a", V(15), fg, 1);
            face.y += hh;
            text(face, "b", V(15), fg, 1);
        } else
            text(face, t, z, disabled ? 0xff8794a0 : fg, equals || cancel || isShift ? 5 : 1);
    }
#undef V
#undef box
#undef text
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
            if (i >= 0 && a->down == i) {
                if (i == PLOT) {
                    AuiRect r = a->r[PLOT];
                    int unit = max(1, min(r.w, r.h) / 12);
                    a->m.cursor =
                        max(-1000000, min(1000000, a->m.cursor + (int)round((e->x - r.x - r.w / 2) /
                                                                            (double)unit)));
                } else if (i == INPUT) {
                    a->m.panel = a->m.menu = 0;
                    Formula *f = &a->m.f;
                    f->caret = pick(a->cells, f->edit.input, e->x - a->r[i].x, e->y - a->r[i].y);
                    f->done = a->m.shift = a->m.once = f->steps = 0;
                    preview(f, 0);
                } else
                    act(a, i);
            }
            a->id = a->down = -1;
        } else if (e->kind == AUI_TOUCH_CANCEL_ALL ||
                   (e->id == a->id && e->kind == AUI_TOUCH_CANCEL))
            a->id = a->down = -1;
        else
            return AUI_ANDROID_HANDLED;
        return AUI_ANDROID_HANDLED | AUI_ANDROID_REDRAW;
    }
    case AUI_ANDROID_BACK:
        if (a->m.binding) {
            finish_bind(&a->m, 0);
            aui_android_draw(activity);
            return AUI_ANDROID_HANDLED;
        }
        if (a->m.menu || a->m.panel || (!a->m.prog && (a->m.f.steps || a->m.shift))) {
            if (a->m.menu)
                a->m.menu = 0;
            else
                a->m.panel = 0;
            a->m.shift = 0;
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
