/* Test against the generated binary64 sources. Derive exact ranks from all integral minors,
 * independently of the calculator's floating-point Gaussian elimination and variable ordering. */
#include "expr.h"
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <string.h>
#include <stdint.h>
enum { maxRows = 3, maxCols = 3 };
typedef int64_t Matrix[3][4];
static uint32_t seed = 0xD30F23;
static int gen(int a) {
    seed = seed * 1664525u + 1013904223u;
    return ((seed >> 8) % (unsigned)(a + a + 1)) - a;
}
static int rank_by_minors(Matrix a, int m, int n) {
    if (m >= 3 && n >= 3)
        for (int x = 0; x < n; x++)
            for (int y = x + 1; y < n; y++)
                for (int z = y + 1; z < n; z++) {
                    if (a[0][x] * (a[1][y] * a[2][z] - a[1][z] * a[2][y]) -
                        a[0][y] * (a[1][x] * a[2][z] - a[1][z] * a[2][x]) +
                        a[0][z] * (a[1][x] * a[2][y] - a[1][y] * a[2][x]))
                        return 3;
                }
    for (int i = 0; i < m; i++)
        for (int j = i + 1; j < m; j++)
            for (int x = 0; x < n; x++)
                for (int y = x + 1; y < n; y++)
                    if (a[i][x] * a[j][y] - a[i][y] * a[j][x])
                        return 2;
    for (int i = 0; i < m; i++)
        for (int j = 0; j < n; j++)
            if (a[i][j])
                return 1;
    return 0;
}
static int errors, total, unique, many, none;
static const char *why(int err) {
    return err == EQ_MANY       ? "many"
           : err == EQ_NONE     ? "none"
           : err == EXPR_OK     ? "unique"
           : err == EQ_COUNT    ? "count"
           : err == EXPR_SYNTAX ? "syntax"
           : err == EQ_TYPE     ? "type"
                                : "other";
}
static void run_one(const char *s, int wanted, int mask, const double *known, int verbose) {
    double v[] = {23.5, -17.25, 59.75}, saved[3];
    memcpy(saved, v, sizeof v);
    double out = 111.75;
    size_t offset = 0;
    char answer[80] = {0};
    int actual = expr_calculate(s, 1, 0, &out, &offset, NULL, NULL, v, answer);
    total++;
    unique += wanted == EXPR_OK;
    many += wanted == EQ_MANY;
    none += wanted == EQ_NONE;
    int bad = actual != wanted;
    if (wanted == EXPR_OK && !bad) {
        for (int j = 0; j < 3; j++)
            if (mask & (1 << j)) {
                bad |= !(fabs(out - v[j]) < 1e-10);
                break;
            }
    }
    for (int j = 0; j < 3; j++) {
        if (wanted == EXPR_OK && (mask & (1 << j))) {
            if (known)
                bad |= !(fabs(v[j] - known[j]) < 1e-9 * (fabs(known[j]) + 1));
        } else
            bad |= v[j] != saved[j];
    }
    if (wanted != EXPR_OK)
        bad |= out != 111.75;
    if (bad)
        errors++;
    if (verbose || (bad && errors <= 25))
        printf(
            "%s expect %s, got %s (%d) input [%s], answer [%s] v=[%.10g,%.10g,%.10g] out=%.10g\n",
            bad ? "FAIL" : "PASS", why(wanted), why(actual), actual, s, answer, v[0], v[1], v[2],
            out);
}
static void known(void) {
    run_one("X+Y=5", EQ_MANY, 3, NULL, 1);
    run_one("X+Y=5;Y=2", EXPR_OK, 3, (double[]){3, 2, 0}, 1);
    run_one("X+Y=5;2X+2Y=10", EQ_MANY, 3, NULL, 1);
    run_one("X+Y=5;2X+2Y=11", EQ_NONE, 3, NULL, 1);
    run_one("X+Y=5;2X+2Y=10;Y=2", EXPR_OK, 3, (double[]){3, 2, 0}, 1);
    run_one("X+Y=5;X-Y=1;Y=2", EXPR_OK, 3, (double[]){3, 2, 0}, 1);
    run_one("X+Y=5;X-Y=1;Y=3", EQ_NONE, 3, NULL, 1);
    run_one("X+Y+Z=10;Y-Z=2", EQ_MANY, 7, NULL, 1);
    run_one("X+Y+Z=10;Y-Z=2;Z=1", EXPR_OK, 7, (double[]){6, 3, 1}, 1);
    run_one("Y=2;Y=2;Y=2", EXPR_OK, 2, (double[]){0, 2, 0}, 1);
    run_one("Y=2;Y=2;Y=3", EQ_NONE, 2, NULL, 1);
    run_one("Z=2;Z+Z=4", EXPR_OK, 4, (double[]){0, 0, 2}, 1);
    run_one("Z=X+1;2Z=2X+2", EQ_MANY, 5, NULL, 1);
    run_one("0X+0Y=0", EQ_MANY, 3, NULL, 1);
    run_one("0X+0Y=1", EQ_NONE, 3, NULL, 1);
    run_one("0X+0Y=0;X+Y=2;X-Y=0", EXPR_OK, 3, (double[]){1, 1, 0}, 1);
    run_one("X+Y=1;2X+2Y=2;0X=1", EQ_NONE, 3, NULL, 1);
    run_one("Y-X=Z+1;Y-X-Z=1", EQ_MANY, 7, NULL, 1);
    run_one("Y-X=Z+1;Y-X-Z=2", EQ_NONE, 7, NULL, 1);
    run_one("Y=2;X=3;X+Y=5", EXPR_OK, 3, (double[]){3, 2, 0}, 1);
    run_one("Y-2X=0;X-0.5Y=0;X=1", EXPR_OK, 3, (double[]){1, 2, 0}, 1);
    run_one("0.1X+0.2Y=0.3;X+2Y=3;Y=1", EXPR_OK, 3, (double[]){1, 1, 0}, 1);
}
static void batch(int m, int n, int decimal, int samples) {
    int before = errors, startUnique = unique, startMany = many, startNone = none;
    for (int t = 0; t < samples; t++) {
        int id[3];
        for (int k = 0; k < 3; k++)
            id[k] = k;
        for (int k = 2; k > 0; k--) {
            int z = abs(gen(20)) % (k + 1);
            int tmp = id[k];
            id[k] = id[z];
            id[z] = tmp;
        }
        int mask = 0;
        for (int k = 0; k < n; k++)
            mask |= 1 << id[k];
        double x[] = {gen(4), gen(4), gen(4)};
        Matrix a = {{0}};
        for (int i = 0; i < m; i++) {
            int k = gen(3);
            for (int j = 0; j < n; j++) {
                a[i][j] = i && t % 4 == 0 ? k * a[0][j] : gen(7);
                a[i][n] += a[i][j] * (int)x[id[j]];
            }
        }
        if (t % 3 == 0)
            a[m - 1][n]++;
        int r = rank_by_minors(a, m, n), b = rank_by_minors(a, m, n + 1);
        int expected = b > r ? EQ_NONE : r < n ? EQ_MANY : EXPR_OK;
        char input[500];
        int length = 0;
        for (int i = 0; i < m; i++) {
            if (i)
                input[length++] = ';';
            for (int j = 0; j < n; j++) {
                if (decimal)
                    length += snprintf(input + length, sizeof input - length,
                                       j ? "%+.1f%c" : "%.1f%c", a[i][j] / 10., 'X' + id[j]);
                else
                    length += snprintf(input + length, sizeof input - length, j ? "%+d%c" : "%d%c",
                                       (int)a[i][j], 'X' + id[j]);
            }
            if (decimal)
                length += snprintf(input + length, sizeof input - length, "=%.1f", a[i][n] / 10.);
            else
                length += snprintf(input + length, sizeof input - length, "=%d", (int)a[i][n]);
        }
        if (expected == EXPR_OK && t % 3 == 0) {
            if (n == 1) {
                for (int i = 0; i < m; i++)
                    if (a[i][0]) {
                        x[id[0]] = (double)a[i][n] / a[i][0];
                        break;
                    }
            } else {
                for (int i = 0; i < m; i++)
                    for (int j = i + 1; j < m; j++) {
                        int d = a[i][0] * a[j][1] - a[i][1] * a[j][0];
                        if (!d)
                            continue;
                        x[id[0]] = (double)(a[i][n] * a[j][1] - a[i][1] * a[j][n]) / d;
                        x[id[1]] = (double)(a[i][0] * a[j][n] - a[i][n] * a[j][0]) / d;
                    }
            }
        }
        run_one(input, expected, mask, x, 0);
    }
    printf("%s %dx%d: %d misses / %d; unique=%d many=%d none=%d\n", decimal ? "decimal" : "integer",
           m, n, errors - before, samples, unique - startUnique, many - startMany,
           none - startNone);
}
static int missingAnswer;
static void run_bind(const char *s, int expected, int mask, const double given[3], int present,
                     const double *known, const char *want, int verbose) {
    double v[] = {23.5, -17.25, 59.75}, saved[3];
    memcpy(saved, v, sizeof v);
    Bindings b = {.mask = mask};
    memcpy(b.value, given, sizeof b.value);
    double out = 111.75;
    size_t offset = 0;
    char buffer[96];
    memset(buffer, 0x3e, sizeof buffer);
    char *answer = buffer + 8;
    answer[0] = 0;
    int rc = expr_solve(s, 1, 0, &out, &offset, v, answer, &b);
    total++;
    unique += expected == EXPR_OK;
    many += expected == EQ_MANY;
    none += expected == EQ_NONE;
    int bad = rc != expected;
    if (rc != EXPR_OK)
        bad |= out != 111.75;
    if (want)
        bad |= strcmp(answer, want) != 0;
    if ((rc == EQ_MANY || rc == EXPR_OK) && !*answer) {
        missingAnswer++;
        bad = 1;
    }
    for (int i = 0; i < 8; i++) {
        if (buffer[i] != 0x3e || buffer[i + 88] != 0x3e)
            bad = 1;
    }
    for (int j = 0; j < 3; j++) {
        if (rc == EXPR_OK && (present & (1 << j))) {
            if (known)
                bad |= !(fabs(v[j] - known[j]) < 1e-9 * (1 + fabs(known[j])));
            if (mask & (1 << j))
                bad |= v[j] != given[j];
        } else
            bad |= v[j] != saved[j];
    }
    if (bad)
        errors++;
    if (verbose || (bad && errors < 25))
        printf("%s expect %s got %s input [%s] fixed 0x%x [%.6g %.6g %.6g] answer [%s] out=%.10g "
               "v=[%.10g,%.10g,%.10g]\n",
               bad ? "FAIL" : "PASS", why(expected), why(rc), s, mask, given[0], given[1], given[2],
               answer, out, v[0], v[1], v[2]);
}
static void demos(void) {
#define D(expr, expected, mask, x, y, z, present, want)                                            \
    run_bind(expr, expected, mask, (double[]){x, y, z}, present, NULL, want, 1)
    D("X+Y=5", EQ_MANY, 0, 0, 0, 0, 3, "X=5-Y");
    D("X+Y=5", EQ_MANY, 4, 0, 0, 7, 3, "X=5-Y");
    D("X+Y=5", EXPR_OK, 2, 0, 2, 0, 3, "X=3  Y=2");
    D("X+Y=5", EXPR_OK, 1, 4, 0, 0, 3, "X=4  Y=1");
    D("X+Y=5", EXPR_OK, 3, 2, 3, 0, 3, "X=2  Y=3");
    D("X+Y=5", EQ_NONE, 3, 2, 4, 0, 3, NULL);
    D("X+Y=5", EXPR_OK, 6, 0, 2, 7, 3, "X=3  Y=2");
    D("X+Y+Z=6", EQ_MANY, 0, 0, 0, 0, 7, "X=6-Y-Z");
    D("X+Y+Z=6", EQ_MANY, 2, 0, 2, 0, 7, "X=4-Z  Y=2");
    D("X+Y+Z=6", EXPR_OK, 6, 0, 2, 1, 7, "X=3  Y=2  Z=1");
    D("X+Y+Z=6;X-Y=1", EQ_MANY, 0, 0, 0, 0, 7, NULL);
    D("X+Y+Z=6;X-Y=1", EXPR_OK, 4, 0, 0, 1, 7, "X=3  Y=2  Z=1");
    D("Y=2X;Z=X+Y", EXPR_OK, 1, 3, 0, 0, 7, "X=3  Y=6  Z=9");
    D("Y=2X;Z=X+Y", EXPR_OK, 2, 0, 6, 0, 7, "X=3  Y=6  Z=9");
    D("Y=2X;Z=X+Y", EXPR_OK, 4, 0, 0, 9, 7, "X=3  Y=6  Z=9");
    D("X^(2)+Y^(2)=25", EXPR_OK, 1, 3, 0, 0, 3, "X=3  Y1=-4  Y2=4");
    D("X^(2)+Y^(2)=25", EXPR_OK, 2, 0, 4, 0, 3, "X1=-3  X2=3  Y=4");
    D("X^(2)+Y^(2)=25", EXPR_OK, 2, 0, 5, 0, 3, "X=0  Y=5");
    D("X^(2)+Y^(2)=25", EQ_NONE, 2, 0, 6, 0, 3, NULL);
    D("Y=X^(2)+Z", EXPR_OK, 6, 0, 7, -2, 7, "X1=-3  X2=3  Y=7  Z=-2");
    D("Y=X^(2)+Z", EXPR_OK, 5, 3, 0, -2, 7, "X=3  Y=7  Z=-2");
    D("X+Y=Z", EQ_NONE, 7, 2, 1, 4, 7, NULL);
    D("2X+Y=5;X-Y=1", EXPR_OK, 2, 0, 1, 0, 3, "X=2  Y=1");
    D("2X+Y=5;X-Y=1", EQ_NONE, 2, 0, 2, 0, 3, NULL);
    D("X*Y=12", EXPR_OK, 2, 0, 3, 0, 3, "X=4  Y=3");
    D("X*Y=12", EQ_NONE, 2, 0, 0, 0, 3, NULL);
    D("X*Y=0", EQ_MANY, 2, 0, 0, 0, 3, NULL);
    D("Y=sin(X)", EXPR_OK, 1, 30, 0, 0, 3, "X=30  Y=0.5");
    D("Y=sin(X)", EXPR_OK, 2, 0, .5, 0, 3, "X=30  Y=0.5");
    D("Y=frac(X,2)", EXPR_OK, 2, 0, 4, 0, 3, "X=8  Y=4");
    D("X^(2)=Y+0Z", EXPR_OK, 6, 0, 1.23456789123e-120, -2.34567891234e-112, 7, NULL);
#undef D
}
static void random_bind(int decimal, int count) {
    int start = errors;
    for (int c = 0; c < count; c++) {
        int rows = 1 + abs(gen(5)) % 3;
        int mask = 1 + abs(gen(20)) % 7;
        double x[] = {gen(4), gen(4), gen(4)};
        Matrix a = {{0}};
        int n = 0;
        for (int j = 0; j < 3; j++)
            if (!(mask & (1 << j)))
                n++;
        char s[256];
        int pos = 0;
        for (int i = 0; i < rows; i++) {
            if (i)
                s[pos++] = ';';
            int b = 0, index = 0;
            for (int j = 0; j < 3; j++) {
                int v = gen(6);
                if (decimal)
                    pos += snprintf(s + pos, sizeof s - pos, j ? "%+.1f%c" : "%.1f%c", v / 10.,
                                    'X' + j);
                else
                    pos += snprintf(s + pos, sizeof s - pos, j ? "%+d%c" : "%d%c", v, 'X' + j);
                b += v * (int)x[j];
                if (!(mask & (1 << j))) {
                    a[i][index++] = v;
                    a[i][n] += v * (int)x[j];
                }
            }
            if (decimal)
                pos += snprintf(s + pos, sizeof s - pos, "=%.1f", b / 10.);
            else
                pos += snprintf(s + pos, sizeof s - pos, "=%d", b);
        }
        int rank = rank_by_minors(a, rows, n);
        int expected = rank < n ? EQ_MANY : EXPR_OK;
        run_bind(s, expected, mask, x, 7, x, NULL, 0);
    }
    printf("%s substituted: %d misses / %d\n", decimal ? "decimal" : "integer", errors - start,
           count);
}
int main(void) {
    known();
    for (int d = 0; d < 2; d++)
        for (int m = 1; m <= 3; m++)
            for (int n = 1; n <= 3; n++)
                if (n != m)
                    batch(m, n, d, 1500);
    seed = 0xD30F23;
    demos();
    random_bind(0, 3000);
    random_bind(1, 3000);
    printf("Systems: %d / %d passed, %d empty result strings.\n", total - errors, total,
           missingAnswer);
    return errors != 0;
}
