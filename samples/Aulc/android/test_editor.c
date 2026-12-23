/* Host-only regression tests. From samples/Aulc:
 * cc -std=c11 -I. -Wall -Wextra -Wno-unused-function android/test_editor.c \
 *    expr.c programmer.c -lm -o /tmp/aulc-editor && /tmp/aulc-editor
 */
#ifndef __ANDROID__
#define __ANDROID__ 1
#endif
#include "programmer.h"
#include "editor.h"
#include <assert.h>
#include <stdlib.h>
static int min(int x, int y) {
    return x < y ? x : y;
}
static int max(int x, int y) {
    return x > y ? x : y;
}
#include "tools.h"

static Model m;
static Formula *const f = &m.f;

/* Empty fields are legal while editing. Broken templates are not. */
static void check(void) {
    const char *s = f->edit.input;
    assert(memchr(s, 0, sizeof f->edit.input));
    int n = (int)strlen(s), depth = 0, reachable = 0;
    int commas[sizeof f->edit.input];
    assert(f->caret >= 0 && f->caret <= n);
    assert(f->recall >= 0 && f->recall <= f->count && f->count <= SAVED);
    for (int k = 0; k < n;) {
        if (k == f->caret)
            reachable = 1;
        int next = advance(s, k);
        assert(next > 0 && next > k && next <= n && back(s, next) == k);
        char ch = s[next - 1];
        if (next != k + 1)
            assert(ch == '(');
        if (ch == '(') {
            commas[depth++] = (!strncmp(s + k, "int(", 4) || !strncmp(s + k, "sum(", 4)) ? 2
                              : !strncmp(s + k, "d(", 2)                                 ? 1
                              : !strncmp(s + k, "log(", 4)
                                  ? -1
                                  : !strncmp(s + k, "frac(", 5) || !strncmp(s + k, "ncr(", 4) ||
                                        !strncmp(s + k, "npr(", 4) || !strncmp(s + k, "rem(", 4) ||
                                        !strncmp(s + k, "gcd(", 4) || !strncmp(s + k, "lcm(", 4);
        } else if (ch == ',') {
            assert(depth && commas[depth - 1]);
            commas[depth - 1] = commas[depth - 1] < 0 ? 0 : commas[depth - 1] - 1;
        } else if (ch == ')') {
            assert(depth && commas[depth - 1] <= 0);
            --depth;
        }
        k = next;
    }
    assert(!depth && (reachable || f->caret == n));
}

static void key(int id) {
    edit_key(&m, id);
    check();
}

#define PRESS(...)                                                                                 \
    do {                                                                                           \
        const int seq[] = {__VA_ARGS__};                                                           \
        for (size_t j = 0; j < sizeof seq / sizeof *seq; ++j)                                      \
            key(seq[j]);                                                                           \
    } while (0)

static void at(const char *text, int pos) {
    assert(!strcmp(f->edit.input, text) && f->caret == pos);
}

static void answer(long double expected) {
    key(EQUAL);
    assert(!f->error && f->done && f->ans == f->result);
    assert(fabsl(f->result - expected) <= 1e-14L * fmaxl(1, fabsl(expected)));
}

static void templates(void) {
    PRESS(FRACTION);
    at("frac(,)", 5);
    PRESS(ONE, DOWN, TWO, UP);
    at("frac(1,2)", 6);
    PRESS(DOWN, RIGHT, RIGHT, PLUS, ROOT, NINE, CLOSE, SQUARE);
    at("frac(1,2)+sqrt(9)^(2)", 21);
    answer(9.5L);
    PRESS(AC, THREE, PLUS, TWO, FRACTION);
    at("3+frac(2,)", 9);
    key(DEL);
    at("3+2", 3);
    PRESS(AC, ROOT, DEL, FRACTION, DEL, POWER, DEL);
    at("", 0);
    PRESS(ROOT, FRACTION, ONE, CLOSE, FOUR, CLOSE, CLOSE);
    answer(.5L);
    PRESS(AC, TWO, POWER, MINUS, THREE, RIGHT, FRACTION, FOUR);
    answer(1.L / 32);
    PRESS(AC, TWO, POWER, THREE, RIGHT, SQUARE);
    answer(64);
    PRESS(AC, TWO, POWER, THREE, SQUARE);
    answer(512);
    PRESS(AC, TWO, SQUARE, LEFT, LEFT, DEL);
    at("2^(2)", 1);
    PRESS(SHIFT, RIGHT);
    at("2^(2)", 5);
    PRESS(AC, TWO, TEN, THREE);
    answer(2000);
    PRESS(AC, SINE, THREE, ZERO, CLOSE, PLUS, ROOT, EIGHT, ONE);
    answer(9.5L);
    PRESS(AC, UNIT, SINE, PI_KEY, OVER, TWO);
    answer(1);
    PRESS(AC, UNIT, SHIFT, SINE, POINT, FIVE);
    answer(30);
    assert(!m.shift && !f->edit.radians);
}

static void history(void) {
    m = (Model){0};
    key(TWO);
    answer(2);
    PRESS(PLUS, THREE);
    at("&+3", 3);
    answer(5);
    key(UP);
    at("2", 1);
    key(DOWN);
    at("&+3", 3);
    assert(f->result == 5 && f->edit.previous == 2);
    PRESS(AC, SEVEN, UP, DOWN);
    at("7", 1);
    PRESS(AC, ANSWER, TIMES, TWO);
    answer(10);
    key(FORMAT);
    assert(m.decimal && f->ans == 10);
    key(RESULT);
    assert(!m.decimal && f->ans == 10);
    PRESS(AC, ONE, OVER, ZERO, EQUAL);
    assert(f->error == EXPR_DIV_ZERO && f->ans == 10 && !f->done);
    PRESS(AC, FRACTION, ONE, EQUAL);
    assert(f->error == EXPR_SYNTAX);
    at("frac(1,)", 7);
    key(TWO);
    answer(.5L);
    PRESS(AC, ONE, FRACTION, ZERO, EQUAL);
    assert(f->error == EXPR_DIV_ZERO);
    at("frac(1,0)", 8);
    PRESS(DEL, TWO, SHIFT, EQUAL);
    assert(f->result == 0.5L && m.once);
    PRESS(PLUS, ONE, EQUAL);
    assert(f->result == 1.5L && !m.once);
    PRESS(AC, TWO, SQUARE, SHIFT, POWER);
    answer(24);
    PRESS(AC, ROOT, MINUS, ONE, EQUAL);
    assert(f->error == EXPR_DOMAIN);
}

static void scientific(void) {
    PRESS(AC, SHIFT, SEVEN, FIVE, RIGHT, TWO);
    answer(10);
    PRESS(AC, SHIFT, EIGHT, FIVE, RIGHT, TWO);
    answer(20);
    PRESS(AC, SHIFT, LOG10_KEY, TWO, RIGHT, EIGHT);
    answer(3);
    PRESS(AC, SHIFT, NINE, SEVEN, RIGHT, THREE);
    answer(1);
    PRESS(AC, TWO, SHIFT, NINE, SEVEN, RIGHT, THREE);
    answer(2);
    PRESS(AC, SHIFT, FOUR, ONE, TWO, RIGHT, EIGHT);
    answer(4);
    PRESS(AC, SHIFT, FIVE, ONE, TWO, RIGHT, EIGHT);
    answer(24);
    PRESS(AC, SHIFT, SEVEN, TWO, RIGHT, THREE, EQUAL);
    assert(f->error == EXPR_DOMAIN);
    prog_key(&m.p, PROG_HEX);
    prog_key(&m.p, 'F');
    prog_key(&m.p, 'F');
    assert(prog_value(&m.p) == 255 && f->error == EXPR_DOMAIN);
}

static void equations_and_calculus(void) {
    m = (Model){0};
    PRESS(TWO, VAR_X, PLUS, VAR_Y, EQ_SIGN, FIVE, NEW_LINE, VAR_X, MINUS, VAR_Y, EQ_SIGN, ONE,
          SOLVE);
    assert(f->done && f->vars[0] == 2 && f->vars[1] == 1);
    PRESS(AC, VAR_X, PLUS, VAR_Y);
    answer(3);
    PRESS(AC, VAR_X, SQUARE, MINUS, FIVE, VAR_X, PLUS, SIX, SOLVE);
    assert(f->done && !strcmp(f->output, "X1=2  X2=3"));
    PRESS(AC, VAR_X, PLUS, VAR_Y, EQ_SIGN, ONE, NEW_LINE, VAR_X, PLUS, VAR_Y, EQ_SIGN, TWO, EQUAL);
    assert(f->error == EQ_NONE);
    PRESS(DEL, ONE, EQUAL);
    assert(f->error == EQ_MANY);
    PRESS(AC, VAR_X, VAR_Y, EQ_SIGN, ONE, NEW_LINE, VAR_Y, EQ_SIGN, TWO, EQUAL);
    assert(f->error == EQ_TYPE);
    PRESS(AC, VAR_X, PLUS, VAR_Y, PLUS, VAR_Z, EQ_SIGN, SIX, NEW_LINE, VAR_Y, EQ_SIGN, TWO,
          NEW_LINE, VAR_Z, EQ_SIGN, THREE, EQUAL);
    assert(f->done && f->vars[0] == 1 && f->vars[1] == 2 && f->vars[2] == 3);
    PRESS(AC, NINE, SHIFT, VAR_Y, AC, VAR_Y);
    answer(9);
    PRESS(AC, SHIFT, TWO, VAR_X, SQUARE, DOWN, ZERO, DOWN, THREE);
    at("int(X^(2),0,3)", 13);
    answer(9);
    PRESS(AC, SHIFT, THREE, VAR_X, CLOSE, ONE, CLOSE, ONE, ZERO, ZERO);
    answer(5050);
    PRESS(AC, SHIFT, ONE, VAR_X, SQUARE, RIGHT, THREE, EQUAL);
    assert(f->done && fabsl(f->ans - 6) < 1e-8L && f->vars[0] == 1);
    PRESS(AC, SHIFT, TWO, DEL);
    at("", 0);
    PRESS(AC, SHIFT, THREE, VAR_X, DOWN, ONE, DOWN, DEL, UP);
    assert(!strcmp(f->edit.input, "sum(X,1,)"));
}

static void extra_modes(void) {
    m = (Model){0};
    tool_key(&m, STAT);
    int values[] = {FOUR, ONE, TWO, THREE};
    for (int i = 0; i < 4; i++) {
        key(values[i]);
        tool_key(&m, EQUAL);
        assert(m.n == i + 1 && !f->edit.input[0]);
    }
    double v[12];
    statistics(&m, v);
    assert(v[0] == 4 && v[1] == 2.5 && v[2] == 10 && v[3] == 30);
    assert(fabs(v[6] - 1.25) < 1e-12 && fabs(v[7] - 5. / 3) < 1e-12);
    assert(v[8] == 1 && v[9] == 4 && v[10] == 2.5 && v[11] == 3);
    tool_key(&m, AUX0);
    assert(m.n == 3);
    tool_key(&m, AUX1);
    assert(!m.n);
    tool_key(&m, TABLE);
    PRESS(AC, VAR_X, SQUARE, MINUS, ONE);
    tool_key(&m, EQUAL);
    Curves g;
    assert(m.panel && !check_curves(&g, f) && sample_curve(g.row, 3, 0) == 8);
    tool_key(&m, AUX4);
    assert(m.mode == GRAPH && m.panel && sample_curve(g.row, -2, 0) == 3);
    tool_key(&m, AUX1);
    tool_key(&m, AUX3);
    assert(ldexp(m.cursor, m.zoom) == 1);
    tool_key(&m, AUX5);
    PRESS(AC, ONE, OVER, VAR_X);
    assert(!check_curves(&g, f) && isnan(sample_curve(g.row, 0, 0)) &&
           sample_curve(g.row, 2, 0) == .5);
    PRESS(AC, VAR_X, SQUARE, PLUS, VAR_Y, SQUARE, EQ_SIGN, TWO, FIVE, NEW_LINE, VAR_Y, EQ_SIGN,
          VAR_X, NEW_LINE, MINUS, VAR_X);
    tool_key(&m, EQUAL);
    assert(m.panel && !check_curves(&g, f) && g.n == 3);
    assert(!strcmp(f->edit.input, "X^(2)+Y^(2)=25;Y=X;-X"));
    assert(!sample_curve(g.row, 3, 4) && sample_curve(g.row + 1, 2, 0) == 2 &&
           sample_curve(g.row + 2, 2, 0) == -2);
    double pair[2];
    assert(ordinate(g.row, 3, 0, 1, pair) == 2 && pair[0] == -4 && pair[1] == 4);
    assert(!ordinate(g.row, 6, 0, 1, pair));
    tool_key(&m, AUX5);
    PRESS(AC, VAR_Y, EQ_SIGN, ROOT, VAR_X, MINUS, ONE, CLOSE, PLUS);
    tool_key(&m, EQUAL);
    assert(!m.panel && f->error == EXPR_SYNTAX);
    PRESS(DEL);
    tool_key(&m, EQUAL);
    assert(m.panel);
    tool_key(&m, AUX5);
    PRESS(AC, VAR_X, EQ_SIGN, TWO);
    assert(!check_curves(&g, f) && ordinate(g.row, 2, 0, 1, pair) == -1);
    PRESS(NEW_LINE);
    tool_key(&m, EQUAL);
    assert(!m.panel && f->error == EXPR_SYNTAX);
    key(AC);
    tool_key(&m, CALC);
}

static void systems(void) {
    m = (Model){0};
    PRESS(VAR_X, PLUS, VAR_Y, EQ_SIGN, FIVE, SOLVE);
    assert(f->error == EQ_MANY && !strcmp(f->output, "X=5-Y"));
    assert(!f->done && !f->ans && !f->vars[0] && !f->vars[1]);
    PRESS(VAR_Z);
    assert(!m.binding);
    PRESS(VAR_Y, ONE, FRACTION, TWO, SOLVE);
    assert(f->done && f->vars[0] == 4.5 && f->vars[1] == 0.5 && f->ans == 4.5);
    PRESS(VAR_Y, THREE, EQ_SIGN);
    assert(f->done && f->ans == 4.5 && f->vars[1] == 0.5);
    PRESS(NEW_LINE);
    assert(!f->edit.fixed.mask && f->error == EQ_MANY);
    PRESS(VAR_X, TWO, SOLVE);
    assert(f->done && f->vars[0] == 2 && f->vars[1] == 3);
    PRESS(AC, VAR_X, PLUS, VAR_Y, PLUS, VAR_Z, EQ_SIGN, SIX, SOLVE, VAR_Y, TWO, SOLVE);
    assert(f->error == EQ_MANY && !strcmp(f->output, "X=4-Z  Y=2"));
    PRESS(VAR_Z, ONE, SOLVE);
    assert(f->done && !strcmp(f->output, "X=3  Y=2  Z=1"));
    PRESS(AC, VAR_X, SQUARE, PLUS, VAR_Y, SQUARE, EQ_SIGN, TWO, FIVE, SOLVE, VAR_X, THREE, SOLVE);
    assert(f->done && !strcmp(f->output, "X=3  Y1=-4  Y2=4"));
    PRESS(VAR_X, SIX, SOLVE);
    assert(f->error == EQ_NONE && f->vars[0] == 3 && f->vars[1] == -4);

    char a[80];
    long double out, vars[3] = {0};
    const char *redundant = "0.2Y+0.7Z=0.1;0.5Y-0.7Z=2.7;0.4Y-0.6Z=2.2";
    assert(!expr_solve(redundant, 0, 0, &out, NULL, vars, a, NULL));
    assert(fabsl(vars[1] - 4) < 1e-12L && fabsl(vars[2] + 1) < 1e-12L);
    assert(expr_solve("X=1;X=1;X=2", 0, 0, &out, NULL, vars, a, NULL) == EQ_NONE);
    assert(expr_solve("X=0;X=1e-85", 0, 0, &out, NULL, vars, a, NULL) == EQ_NONE);
    assert(!expr_solve("X=1;2X=2", 0, 0, &out, NULL, vars, a, NULL) && out == 1);
    assert(expr_solve("X+Y=5;X+Y=5", 0, 0, &out, NULL, vars, a, NULL) == EQ_MANY);
    assert(expr_solve("X+Y+Z=6;X-Y=1", 0, 0, &out, NULL, vars, a, NULL) == EQ_MANY);
    Bindings b = {.mask = 4, .value = {0, 0, 1}};
    assert(!expr_solve("X+Y+Z=6;X-Y=1", 0, 0, &out, NULL, vars, a, &b));
    assert(vars[0] == 3 && vars[1] == 2 && vars[2] == 1);
    assert(expr_solve("X+Y=5", 0, 0, &out, NULL, vars, a, &b) == EQ_MANY && !strcmp(a, "X=5-Y"));
    m = (Model){0};
}

static void boundaries(void) {
    key(AC);
    for (size_t i = 1; i < sizeof f->edit.input; ++i)
        key(ZERO);
    key(FRACTION);
    assert(f->overflow && f->caret == 512);
    PRESS(DEL, TWO);
    answer(2);
    key(AC);
    for (int i = 0; i <= EXPR_MAX_DEPTH; ++i)
        key(OPEN);
    PRESS(ONE, EQUAL);
    assert(f->error == EXPR_LIMIT);
    key(AC);
    for (int i = 0; i < EXPR_MAX_DEPTH; ++i)
        key(OPEN);
    PRESS(TWO, SQUARE, EQUAL);
    assert(f->error == EXPR_LIMIT && f->edit.input[f->caret] == '^');
    key(AC);
    unsigned seed = 1601;
    for (int i = 0; i < 25000; ++i) {
        seed = seed * 1664525u + 1013904223u;
        int i = (int)((seed >> 8) % (EQUAL + 7));
        key(i <= EQUAL ? i : i - EQUAL + VAR_X - 1);
    }
}

int main(void) {
    templates();
    history();
    scientific();
    equations_and_calculus();
    extra_modes();
    systems();
    boundaries();
    puts("Aulc Android editor checks passed");
    return 0;
}
