/* Private helpers for expr.c. Only evaluate the syntax accepted by the
 * expression parser. Every row has one equality and shares the same Ans. */
/* Elimination and discriminants often subtract almost equal intermediates.
 * Use a relative roundoff allowance so small inputs keep their scale. */
static long double difference(long double a, long double b) {
    long double d = a - b;
    return fabsl(d) <= 32 * LDBL_EPSILON * fabsl(a) ? 0 : d;
}

static long double residual(Parser *p, const char *s) {
    p->p = s;
    p->err = 0;
    long double left = parse(p, 1, 0);
    int d = p->order;
    if (!take(p, "="))
        return fail(p, EXPR_SYNTAX, p->p);
    long double right = parse(p, 1, 0);
    if (!p->err && *p->p && *p->p != ';')
        return fail(p, EXPR_SYNTAX, p->p);
    if (p->order < d)
        p->order = d;
    return difference(left, right);
}

/* One real root of a non-polynomial expression. Confirm convergence in
 * both x and f(x); a sign change across a pole alone is not a solution. */
static int iterate(Parser p, const char *row, long double *x) {
    for (int start = 0; start < 7; start++) {
        *x = (signed char[]){0, 10, -10, 100, -100, 1, -1}[start] / 10.L;
        for (int i = 0; i < 42; i++) {
            long double a = *x, h = (1 + fabsl(a)) * 1e-6L;
            long double y = residual(&p, row);
            if (p.err)
                break;
            if (y == 0)
                return 0;
            *x = a + h;
            long double next = residual(&p, row);
            if (p.err || next == y)
                break;
            long double step = y * h / (next - y);
            *x = a - step;
            if (!isfinite(*x))
                break;
            if (fabsl(step) <= 1e-12L * (1 + fabsl(a)) && fabsl(residual(&p, row)) < 1e-10L &&
                !p.err)
                return 0;
        }
    }
    return EQ_FIND;
}

static int equations(Parser p, long double *vars, long double *out, char *answer, size_t *error,
                     const Bindings *fixed) {
    const char *src = p.p, *row = src;
    p.step = NULL;
    p.busy = 1; /* Do not nest integral, sum or derivative sampling in a solve. */
    long double v[3] = {0}, m[3][4] = {0}, r[3] = {0};
    int id[3], n = 0, rows = 1, roots = 0;
    int present = 0;
    for (int j = 0; j < 3; j++) {
        if (!strchr(src, 'X' + j))
            continue;
        present |= 1 << j;
        if (fixed && (fixed->mask & (1 << j)))
            v[j] = fixed->value[j];
        else
            id[n++] = j;
    }
    for (const char *c = src; *c; c++)
        rows += *c == ';';
    if (!present || rows > 3)
        return EQ_COUNT;
    p.vars = v;
    for (int i = 0; i < rows; i++) {
        long double c = residual(&p, row);
        int deg = p.order;
        if (p.err == EQ_TYPE)
            return p.err;
        if (rows == 1 && n == 1 &&
            (deg > 2 || (p.err && p.err != EXPR_SYNTAX && p.err != EXPR_LIMIT))) {
            int err = iterate(p, row, v + id[0]);
            if (err)
                return err;
            r[0] = v[id[0]];
            roots = 1;
            break;
        }
        if (p.err) {
            if (error)
                *error = (size_t)(p.bad - src);
            return p.err;
        }
        if ((n > 1 || rows > 1) && deg > 1)
            return EQ_TYPE;
        m[i][n] = -c;
        for (int j = 0; j < n; j++) {
            v[id[j]] = 1;
            long double pos = residual(&p, row);
            if (p.err)
                return p.err;
            long double a = 0, b = difference(pos, c);
            if (deg == 2) {
                v[id[j]] = -1;
                long double neg = residual(&p, row);
                if (p.err)
                    return p.err;
                a = difference((pos + neg) / 2, c);
                b = difference(pos, neg) / 2;
            }
            /* If the leading coefficient lost digits to cancellation at
             * unit scale, estimate it again where that term dominates.
             * Reject a zero probe: X+1=X also rounds to zero far away. */
            if (fabsl(deg == 2 ? a : b) < 0x1p-12 * (fabsl(c) + fabsl(b))) {
                Parser probe = p;
                long double h = 0x1p+448; /* Exact binary rescaling. */
                v[id[j]] = h;
                long double y = residual(&probe, row);
                if (!probe.err && y) {
                    long double t = (y - c) / h;
                    if (deg == 2)
                        a = difference(t, b) / h;
                    else
                        b = t;
                }
            }
            v[id[j]] = 0;
            m[i][j] = b;
            if (a) {
                long double delta = difference(b * b, 4 * a * c);
                if (delta < 0)
                    return EQ_NONE;
                long double q = -(b + copysignl(sqrtl(delta), b)) / 2;
                r[0] = q / a;
                roots = 1;
                if (delta) {
                    r[1] = c / q;
                    roots = 2;
                }
                if (r[0] > r[1] && roots == 2) {
                    long double swap = r[0];
                    r[0] = r[1];
                    r[1] = swap;
                }
            }
        }
        if (i + 1 < rows)
            row = p.p + 1;
    }
    if (!roots) {
        /* Gauss-Jordan with pivoting. Distinguish inconsistent and
         * underdetermined systems before reporting the variable values. */
        int rank = 0, pivot[3];
        /* Carry the sum of absolute RHS contributions through each row
         * operation. A redundant decimal row may retain roundoff after
         * several subtractions, even if the last subtraction was exact. */
        long double scale[3];
        for (int i = 0; i < rows; i++)
            scale[i] = fabsl(m[i][n]);
        for (int j = 0; j < n && rank < rows; j++) {
            int best = rank;
            for (int i = rank; i < rows; i++)
                if (fabsl(m[i][j]) > fabsl(m[best][j]))
                    best = i;
            long double div = m[best][j];
            if (!div)
                continue;
            long double s = scale[best];
            scale[best] = scale[rank];
            scale[rank] = s / fabsl(div);
            for (int k = j; k <= n; k++) {
                long double t = m[best][k];
                m[best][k] = m[rank][k];
                m[rank][k] = t / div;
            }
            for (int i = 0; i < rows; i++)
                if (i != rank) {
                    long double t = m[i][j];
                    scale[i] += fabsl(t) * scale[rank];
                    for (int k = j; k <= n; k++)
                        m[i][k] = difference(m[i][k], t * m[rank][k]);
                }
            pivot[rank++] = j;
        }
        for (int i = rank; i < rows; i++)
            if (fabsl(m[i][n]) > 32 * LDBL_EPSILON * scale[i])
                return EQ_NONE;
        if (rank < n) {
            /* The non-pivot columns are free. Only display the reduced
             * equations. Do not set the free coordinates to zero. */
            int pos = 0;
            for (int i = 0; i < rank; i++) {
                int j = pivot[i];
                pos += snprintf(answer + pos, 80 - pos, "%s%c=", i ? "  " : "", 'X' + id[j]);
                int begin = pos;
                if (m[i][n] != 0)
                    pos += snprintf(answer + pos, 80 - pos, "%.6Lg", m[i][n]);
                for (int k = j + 1; k < n; k++)
                    if (m[i][k] != 0) {
                        long double t = -m[i][k];
                        if (t < 0 || pos > begin)
                            answer[pos++] = t < 0 ? '-' : '+';
                        if (fabsl(t) != 1)
                            pos += snprintf(answer + pos, 80 - pos, "%.6Lg", fabsl(t));
                        answer[pos++] = 'X' + id[k];
                    }
                if (pos == begin)
                    answer[pos++] = '0';
            }
            answer[pos] = 0;
            if (!rank)
                pos = snprintf(answer, 80, "任意值");
            for (int j = 0; j < 3; j++)
                if (fixed && (fixed->mask & present & (1 << j)))
                    pos += snprintf(answer + pos, 80 - pos, "  %c=%.6Lg", 'X' + j, v[j]);
            return EQ_MANY;
        }
        for (int i = 0; i < n; i++)
            r[pivot[i]] = m[i][n];
    }
    for (int i = 0; i < (roots ? roots : n); i++)
        if (!isfinite(r[i]) || fabsl(r[i]) > DBL_MAX)
            return EXPR_OVERFLOW;
    for (int i = 0; i < n; i++)
        v[id[i]] = r[i];
    int pos = 0;
    for (int i = 0; i < 3; i++)
        if (present & (1 << i)) {
            int pair = roots == 2 && i == id[0];
            for (int k = 0; k <= pair; k++) {
                long double value = pair ? r[k] : v[i];
                pos += snprintf(answer + pos, 80 - pos, "%s%c%s=%.*Lg", pos ? "  " : "", 'X' + i,
                                pair ? (k ? "2" : "1") : "", roots == 2 && present == 7 ? 7 : 12,
                                value == 0 ? 0.L : value);
            }
            if (vars)
                vars[i] = v[i];
        }
    *out = n ? r[0] : v[__builtin_ctz((unsigned)present)];
    return 0;
}
