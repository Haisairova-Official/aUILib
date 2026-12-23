/* Rows live in a temporary copy: sampling must never rewrite editor data,
 * Ans, saved memories or persisted pointers. An empty rhs denotes y=f(x). */
#ifndef AULC_CURVES_H
#define AULC_CURVES_H
enum { CURVE_MAX = 3 };
typedef struct {
    const char *lhs, *rhs;
    Formula *f;
} Curve;
typedef struct {
    char input[sizeof(((Expression *)0)->input)];
    Curve row[CURVE_MAX];
    int n;
} Curves;

static void eval_side(Formula *f, const char *s, double x, double y, double *value) {
    long double vars[] = {x, y, f->vars[2]}, v;
    int e = expr_calculate(s, !f->edit.radians, f->edit.previous, &v, NULL, NULL, NULL, vars, NULL);
    *value = e ? NAN : (double)v;
}

static double sample_curve(const Curve *c, double x, double y) {
    double a, b;
    eval_side(c->f, c->lhs, x, c->rhs ? y : c->f->vars[1], &a);
    if (!c->rhs)
        return a;
    eval_side(c->f, c->rhs, x, y, &b);
    return a - b;
}

/* Explicit rows get the original 1D fast path. Accept either order of
 * the equality, but leave Y on the right of Y=...Y... as a coordinate. */
static int split_curves(Curves *g, Formula *f) {
    char *s = strcpy(g->input, f->edit.input);
    g->n = 0;
    do {
        if (g->n == CURVE_MAX)
            return EXPR_LIMIT;
        char *next = strchr(s, ';');
        if (next)
            *next++ = 0;
        char *b = strchr(s, '=');
        if (b) {
            *b++ = 0;
            if (!strcmp(s, "Y") && !strchr(b, 'Y')) {
                s = b;
                b = NULL;
            } else if (!strcmp(b, "Y") && !strchr(s, 'Y'))
                b = NULL;
        }
        g->row[g->n++] = (Curve){s, b, f};
        if (!*s || (b && !*b))
            return EXPR_SYNTAX;
        s = next;
    } while (s);
    return 0;
}

static int check_curves(Curves *g, Formula *f) {
    int err = split_curves(g, f);
    if (err)
        return err;
    for (int i = 0; i < g->n; i++) {
        Curve *c = g->row + i;
        for (int k = 0; k < 1 + !!c->rhs; k++) {
            const char *s = k ? c->rhs : c->lhs;
            int e = (strstr(s, "int(") || strstr(s, "sum(")) ? EXPR_LIMIT : expr_syntax(s);
            if (e) {
                g->n = i + 1;
                return e;
            }
        }
    }
    return 0;
}

/* A table cell lists the first two Y intercepts on a vertical slice.
 * Keep grid zeros once and reject poles by checking residual reduction. */
static int ordinate(const Curve *c, double x, double cy, double step, double out[2]) {
    if (!c->rhs) {
        out[0] = sample_curve(c, x, 0);
        return isfinite(out[0]);
    }
    if (!strchr(c->lhs, 'Y') && !strchr(c->rhs, 'Y'))
        return sample_curve(c, x, 0) == 0 ? -1 : 0;
    double prev = NAN, h = step / 8;
    int count = 0;
    for (int i = -48; i <= 48; i++) {
        double y = cy + i * h, v = sample_curve(c, x, y);
        if (v == 0) {
            if (prev != 0)
                out[count++] = y;
        } else if (isfinite(prev) && isfinite(v) && prev != 0 && ((prev < 0) != (v < 0))) {
            double a = y - h, b = y;
            for (int k = 0; k < 32; k++) {
                double mid = (a + b) / 2, q = sample_curve(c, x, mid);
                if (!isfinite(q))
                    break;
                if ((q < 0) == (prev < 0))
                    a = mid;
                else
                    b = mid;
            }
            double root = (a + b) / 2;
            if (fabs(sample_curve(c, x, root)) < 1e-5 * (fabs(prev) + fabs(v)))
                out[count++] = root;
        }
        if (count == 2)
            break;
        prev = v;
    }
    return count;
}

static void print_y(char *t, int n, const double y[2], int precision) {
    if (n <= 0)
        strcpy(t, n ? "全部 Y" : "—");
    else if (n == 1)
        snprintf(t, 80, "%.*g", precision, y[0]);
    else if (y[0] == -y[1])
        snprintf(t, 80, "±%.6g", y[1]);
    else
        snprintf(t, 80, "%.5g, %.5g", y[0], y[1]);
}
#endif
