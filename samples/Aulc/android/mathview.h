/* The scale-free math run also maps every legal insertion point to a
 * location. No tree allocations and no parsing of partially typed numbers. */
#ifndef AULC_MATHVIEW_H
#define AULC_MATHVIEW_H

typedef struct {
    int x, y, w, em, up, down;
    char text[12];
    enum { GLYPH, BAR, RADICAL, BLANK } shape;
} Cell;
typedef struct {
    int w, up, down, end;
} Run;

static int max(int x, int y) {
    return x > y ? x : y;
}
static void move_run(Cell *cells, int first, int end, int x, int y) {
    for (int i = first; i <= end; i++) {
        cells[i].x += x;
        cells[i].y += y;
    }
}
static Run measure(Cell *cells, const char *s, int start, int em) {
    Run line = {0, em * 55 / 100, em * 55 / 100, start};
    for (int i = start;;) {
        Cell *c = cells + i;
        c->x = line.w;
        c->em = em;
        char ch = s[i];
        if (ch == ';') {
            Run next = measure(cells, s, i + 1, em);
            int dy = line.down + next.up + em / 9;
            move_run(cells, i + 1, next.end, 0, dy);
            line.w = max(line.w, next.w);
            line.down = dy + next.down;
            line.end = next.end;
            return line;
        }
        if (!ch || ch == ',' || ch == ')') {
            if (i == start && i > 0) {
                c->shape = BLANK;
                c->w = line.w = em * 3 / 4;
            }
            line.end = i;
            return line;
        }
        int next = advance(s, i);
        if (s[next - 1] != '(') {
            const char *mark = ch == '*'   ? "×"
                               : ch == '/' ? "÷"
                               : ch == '-' ? "−"
                               : ch == '#' ? "π"
                               : ch == '&' ? "Ans"
                               : ch == '~' ? "e"
                                           : NULL;
            if (mark)
                strcpy(c->text, mark);
            else
                c->text[0] = ch;
            c->w = em *
                   (ch == '&'                ? 185
                    : ch == '.' || ch == '!' ? 35
                    : numeric(ch)            ? 60
                                             : 85) /
                   100;
            line.w += c->w;
            i = next;
            continue;
        }
        int frac = ch == 'f', root = !strncmp(s + i, "sqrt(", 5) || !strncmp(s + i, "cbrt(", 5);
        int power = ch == '^';
        int limits = ch == 'i' || !strncmp(s + i, "sum(", 4);
        int logbase = ch == 'l' && next - i == 4 && s[split_at(s, next - 1)] == ',';
        int sub = logbase         ? max(52, em * 2 / 3)
                  : frac || power ? max(52, em * (frac ? 81 : 72) / 100)
                                  : em;
        Run a = measure(cells, s, next, sub), b = {0};
        int mid = a.end, end = mid;
        if (s[mid] == ',') {
            b = measure(cells, s, mid + 1, limits ? max(52, em * 2 / 3) : logbase ? em : sub);
            end = b.end;
        }
        int x = line.w;
        if (limits && s[end] == ',') {
            /* The body stays at the baseline. Map the two remaining
             * argument runs to the lower and upper limits. */
            int bound = max(52, em * 2 / 3);
            int lower = mid + 1, upper = end + 1;
            Run hi = measure(cells, s, upper, bound);
            end = hi.end;
            strcpy(c->text, ch == 'i' ? "∫" : "Σ");
            c->em = em * (ch == 'i' ? 13 : 15) / 10;
            c->w = em * 11 / 10;
            int block = max(c->w, max(b.w, hi.w));
            c->w = block;
            int off = em * (ch == 'i' ? 68 : 56) / 100;
            move_run(cells, lower, upper - 1, x + (block - b.w) / 2, off + b.up);
            move_run(cells, upper, end, x + (block - hi.w) / 2, -off - hi.down);
            x += block + em / 8;
            move_run(cells, next, mid, x, 0);
            line.w = x + a.w;
            if (ch == 'i') {
                strcpy(cells[mid].text, "dX");
                cells[mid].w = em * 135 / 100;
                line.w += cells[mid].w;
            }
            line.up = max(line.up, max(a.up, off + hi.up + hi.down));
            line.down = max(line.down, max(a.down, off + b.up + b.down));
        } else if (frac) {
            c->shape = BAR;
            c->w = max(a.w, b.w) + em * 36 / 100;
            int delta = em / 9;
            move_run(cells, next, mid, x + (c->w - a.w) / 2, -delta - a.down);
            move_run(cells, mid + 1, end, x + (c->w - b.w) / 2, delta + b.up);
            line.up = max(line.up, a.up + a.down + delta);
            line.down = max(line.down, b.up + b.down + delta);
            line.w += c->w;
        } else if (power) {
            int offset = em * 43 / 100 + max(0, a.down - sub / 2);
            move_run(cells, next, end, x, -offset);
            line.up = max(line.up, a.up + offset);
            line.w += a.w + em / 12;
        } else if (root) {
            c->shape = RADICAL;
            c->up = a.up + em / 12;
            c->down = a.down;
            c->w = a.w + em * 95 / 100;
            move_run(cells, next, end, x + em * 75 / 100, 0);
            line.up = max(line.up, c->up + em / 16);
            line.down = max(line.down, c->down);
            line.w += c->w;
        } else {
            int n = next - i;
            memcpy(c->text, s + i, (size_t)n);
            if (ch == 'r')
                strcpy(c->text, "mod(");
            if (ch == 'a' && n == 5)
                snprintf(c->text, sizeof c->text, "%.3s⁻¹(", s + i + 1);
            c->w = em * (n == 1 ? 42 : n == 3 ? 130 : n == 5 ? 257 : 200) / 100;
            if (ch == 'd') {
                strcpy(c->text, "d/dx(");
                c->w = em * 23 / 10;
            }
            if (logbase) {
                c->text[3] = 0;
                c->w = em * 14 / 10;
            }
            int offset = logbase ? em * 4 / 10 : 0;
            x += c->w;
            move_run(cells, next, mid, x, offset);
            a.down += offset;
            x += a.w;
            if (mid < end) {
                cells[mid].text[0] = logbase ? '(' : ',';
                cells[mid].up = offset;
                cells[mid].w = em * 45 / 100;
                x += cells[mid].w;
                move_run(cells, mid + 1, end, x, 0);
                x += b.w;
            }
            cells[end].text[0] = ')';
            cells[end].w = em * 42 / 100;
            line.up = max(line.up, max(a.up, b.up));
            line.down = max(line.down, max(a.down, b.down));
            line.w = x + cells[end].w;
        }
        i = end + 1;
    }
}

/* Only recognize compact display forms; subsequent calculations and Ans
 * always use the original long double. Never round a small nonzero to 0. */
static int natural(double value, char out[80]) {
    double x = fabs(value);
    if (x < 1e-12 || x >= 1e6 || x == (int)x)
        return 0;
    for (int kind = 0; kind < 3; kind++) {
        int limit = kind == 0 ? 1000 : kind == 1 ? 120 : 16;
        for (int q = 1; q <= limit; q++) {
            double y = x * q;
            if (kind == 1)
                y /= 3.141592653589793;
            if (kind == 2)
                y *= y;
            if (y >= 1e7)
                break;
            int n = (int)(y + 0.5);
            if (!n || fabs(y - n) > 2e-15 * y)
                continue;
            if (kind == 0 && q == 1)
                return 0;
            char num[32];
            if (kind == 2) {
                if (n > 9999)
                    break;
                int factor = 1;
                for (int j = 2; j * j <= n; j++) {
                    while (n % (j * j) == 0) {
                        n /= j * j;
                        factor *= j;
                    }
                }
                if (factor > 1)
                    snprintf(num, sizeof num, "%dsqrt(%d)", factor, n);
                else
                    snprintf(num, sizeof num, "sqrt(%d)", n);
            } else if (kind && n == 1)
                strcpy(num, "#");
            else
                snprintf(num, sizeof num, "%d%s", n, kind ? "#" : "");
            const char *sign = value < 0 ? "-" : "";
            if (q == 1)
                snprintf(out, 80, "%s%s", sign, num);
            else
                snprintf(out, 80, "%sfrac(%s,%d)", sign, num, q);
            return 1;
        }
    }
    return 0;
}

static void stroke(const AuiSurface *s, int x, int y, int x2, int y2, int pen, unsigned ink) {
    int n = max(1, max(abs(x2 - x), abs(y2 - y)));
    for (int i = 0; i <= n; i++)
        aui_round(s, &(AuiRect){x + (x2 - x) * i / n, y + (y2 - y) * i / n, pen, pen}, pen / 2,
                  ink);
}

/* Use a sub-surface so even very long or deeply nested input stays inside
 * the display. Coordinates in cells are left in pixels for touch picking. */
static void math_view(void *activity, const AuiSurface *s, AuiRect r, Cell *cells, const char *str,
                      int caret, int size, unsigned ink, unsigned accent, int output,
                      const unsigned *row_colors) {
    if (r.w < 1 || r.h < 1)
        return;
    memset(cells, 0, (strlen(str) + 1) * sizeof(Cell));
    Run run = measure(cells, str, 0, 100);
    int e = min(size, r.h * 100 / (run.up + run.down + 10));
    int width = run.w + 26;
    if (output || strchr(str, ';'))
        e = min(e, max(size / 3, r.w * 100 / width));
    else
        e = max(e, size / 2);
    e = max(1, e);
    const AuiSurface crop = {s->pixels + r.y * s->stride + r.x, r.w, r.h, s->stride};
    int x0 = output ? r.w - width * e / 100 : e / 8;
    int y0 = (r.h + (run.up - run.down) * e / 100) / 2;
    int focus = caret < 0 ? run.end : caret;
    if (!output && width * e / 100 > r.w)
        x0 += min(0, max(r.w - width * e / 100, r.w * 3 / 4 - cells[focus].x * e / 100));
    if ((run.up + run.down) * e / 100 > r.h)
        y0 = r.h / 2 - cells[focus].y * e / 100;
    int rowIndex = 0;
    for (int i = 0; i <= run.end; i++) {
        if (i && str[i - 1] == ';' && rowIndex < 2)
            rowIndex++;
        if (row_colors)
            ink = row_colors[rowIndex];
        Cell *c = cells + i;
        if (!c->em)
            continue;
        int x = c->x = x0 + c->x * e / 100, y = c->y = y0 + c->y * e / 100;
        int z = c->em = max(1, c->em * e / 100), w = c->w * e / 100;
        int pen = max(1, z / 18);
        if (x + w < 0 || x >= r.w)
            continue;
        if (c->shape == BAR)
            aui_round(&crop, &(AuiRect){x + pen, y - pen / 2, w - 2 * pen, pen}, 0, ink);
        else if (c->shape == RADICAL) {
            int top = y - c->up * e / 100, low = y + c->down * e / 100 - pen;
            int b = x + z * 30 / 100, edge = x + z * 65 / 100;
            stroke(&crop, x + pen, y + z / 10, x + z / 7, y, pen, ink);
            stroke(&crop, x + z / 7, y, b, low, pen, ink);
            stroke(&crop, b, low, edge, top, pen, ink);
            aui_round(&crop, &(AuiRect){edge, top, x + w - edge, pen}, 0, ink);
            if (str[i] == 'c')
                label(activity, &crop, &(AuiRect){x, y - z * 65 / 100, z / 3, z * 65 / 100}, "3",
                      z / 2, ink, 1);
        } else {
            if (c->shape == BLANK) {
                int t = z * 3 / 4;
                w = t;
                aui_round(&crop, &(AuiRect){x + pen, y - t / 2, w - 2 * pen, t}, pen, accent);
                aui_round(&crop, &(AuiRect){x + 2 * pen, y - t / 2 + pen, w - 4 * pen, t - 2 * pen},
                          0, s->pixels[(r.y + r.h - 1) * s->stride + r.x]);
                x += w;
                w = z * (!strcmp(c->text, "dX") ? 135 : 42) / 100;
            }
            if (*c->text) {
                if (c->up) {
                    int offset = c->up * e / 100;
                    y -= offset;
                    z = offset * 5 / 2;
                    w = z * 42 / 100;
                }
                AuiRect area = {x - pen, y - z * 7 / 10, w + 2 * pen, z * 14 / 10};
                if (!digits(&crop, area, c->text, z, ink, 1))
                    aui_android_label(activity, &crop, &area, c->text,
                                      &(AuiFont){NULL, z, 500, ink, 1});
            }
        }
    }
    if (caret >= 0) {
        Cell c = cells[caret];
        int pen = max(2, e / 14);
        aui_round(&crop, &(AuiRect){c.x - pen / 2, c.y - c.em / 2, pen, c.em}, pen / 2, accent);
    }
}

static int pick(Cell *cells, const char *s, int x, int y) {
    long best = 1L << 60;
    int hit = 0;
    int n = (int)strlen(s);
    for (int i = 0; i <= n; i++)
        if (cells[i].em) {
            long dx = x - cells[i].x, dy = y - cells[i].y;
            long d = dx * dx + dy * dy;
            if (d < best) {
                best = d;
                hit = i;
            }
        }
    return hit;
}
#endif
