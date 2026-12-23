/* Marching squares with two rolling scanlines. Cost and memory stay
 * bounded on high-DPI screens. No allocation on a gesture or redraw. */
#ifndef AULC_PLOT_H
#define AULC_PLOT_H
typedef struct {
    AuiSurface crop;
    int ox, oy, unit, pen;
    double cx, cy, step;
} Viewport;
static double field(const Curve *c, const Viewport *v, double px, double py) {
    return sample_curve(c, v->cx + (px - v->ox) * v->step / v->unit,
                        v->cy - (py - v->oy) * v->step / v->unit);
}
static void contour(const Curve *c, const Viewport *v, unsigned color) {
    const AuiSurface *s = &v->crop;
    enum { GRID = 120 };
    double grid[2][GRID + 1];
    int w = s->width, h = s->height;
    int nx = min(w, GRID), ny = min(h, GRID);
    for (int j = 0; j <= ny; j++) {
        double *row = grid[j % 2], *last = grid[1 - j % 2];
        int y = j * h / ny, yp = (j - 1) * h / ny;
        for (int i = 0; i <= nx; i++) {
            int x = i * w / nx, xp = (i - 1) * w / nx;
            row[i] = field(c, v, x, y);
            if (!j || !i)
                continue;
            double q[] = {last[i - 1], last[i], row[i], row[i - 1]};
            int xx[] = {xp, x, x, xp}, yy[] = {yp, yp, y, y}, ex[4], ey[4], n = 0;
            /* Edge order: top, right, bottom, left. Check the residual
             * at the interpolated zero to avoid tracing discontinuities. */
            for (int k = 0; k < 4; k++) {
                int r = (k + 1) % 4;
                double a = q[k], b = q[r];
                if (!isfinite(a) || !isfinite(b)) {
                    n = 0;
                    break;
                }
                /* A repeated root can touch a grid edge without a sign change. */
                if (a == 0 && b == 0 && isfinite(q[(k + 2) % 4]) && q[(k + 2) % 4] != 0)
                    stroke(s, xx[k], yy[k], xx[r], yy[r], v->pen, color);
                if ((a < 0) == (b < 0))
                    continue;
                double t = a / (a - b);
                double u = xx[k] + t * (xx[r] - xx[k]), z = yy[k] + t * (yy[r] - yy[k]);
                if (t > 0 && t < 1 && !(fabs(field(c, v, u, z)) < .95 * fmin(fabs(a), fabs(b)))) {
                    n = 0;
                    break;
                }
                ex[n] = (int)round(u);
                ey[n++] = (int)round(z);
            }
            int start = 0;
            if (n == 4)
                start = (field(c, v, (x + xp) * .5, (y + yp) * .5) < 0) != (q[0] < 0);
            if (n == 2 || n == 4)
                for (int k = start; k < n; k += 2) {
                    int b = (k + 1) % n;
                    stroke(s, ex[k], ey[k], ex[b], ey[b], v->pen, color);
                }
        }
    }
}

static __attribute__((noinline)) void plot_curve(const Curve *c, const Viewport *v,
                                                 unsigned color) {
    const AuiSurface *s = &v->crop;
    if (c->rhs) {
        contour(c, v, color);
        return;
    }
    int n = min(s->width, 480), prev = 0, last = 0, valid = 0;
    for (int j = 0; j <= n; j++) {
        int px = j * (s->width - 1) / n;
        double value = field(c, v, px, 0);
        double yv = v->oy - (value - v->cy) * v->unit / v->step;
        if (!isfinite(yv) || yv < -s->height || yv > 2 * s->height) {
            valid = 0;
            continue;
        }
        int py = (int)round(yv);
        if (valid && abs(py - last) < s->height) {
            double mid = v->oy - (field(c, v, (prev + px) * .5, 0) - v->cy) * v->unit / v->step;
            if (fabs(mid - (last + py) * .5) < max(2, s->height / 32))
                stroke(s, prev, last, px, py, v->pen, color);
        }
        valid = 1;
        prev = px;
        last = py;
    }
}
#endif
