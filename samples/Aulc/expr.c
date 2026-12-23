/* Expression mode of the Aulc sample. Ordinary keypad arithmetic is separate. */
#include "expr.h"
#include <errno.h>
#include <float.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    const char *p, *bad;
    int degrees, err, order, busy, syntax, fixed;
    long double *vars;
    long double ans;
    void (*step)(void *, const char *);
    void *ctx;
} Parser;

enum {
    ADD,
    SUB,
    MUL,
    DIV,
    MOD,
    POW,
    FACT,
    PERCENT,
    NEG,
    SIN,
    COS,
    TAN,
    ASIN,
    ACOS,
    ATAN,
    LN,
    LOG,
    EXP,
    SQRT,
    CBRT,
    ABS,
    FRAC,
    NCR,
    NPR,
    GCD,
    LCM,
    DIFF,
    INTEG,
    SUM,
    PI,
    E,
    ANS
};
static const char names[][5] = {"+",   "−",   "×",    "÷",    "mod",  "^",    "!",    "%",
                                "−",   "sin", "cos",  "tan",  "asin", "acos", "atan", "ln",
                                "log", "exp", "sqrt", "cbrt", "abs",  "frac", "ncr",  "npr",
                                "gcd", "lcm", "d",    "int",  "sum",  "pi",   "e",    "ans"};
static const long double pi = 3.141592653589793238462643383279502884L;

static long double fail(Parser *p, int code, const char *at) {
    if (!p->err) {
        p->err = code;
        p->bad = at;
    }
    return 0;
}

#ifdef AULC_TOUCH_ASCII
/* Android's structured editor emits only ASCII operators, numeric
 * literals and function names, without whitespace. The alternate
 * spellings and Unicode tokens remain available to the public parser. */
static void spaces(Parser *p) {
    (void)p;
}
static __attribute__((always_inline)) inline int take(Parser *p, const char *token) {
    if (token[1] || *p->p != token[0])
        return 0;
    p->p++;
    return 1;
}

#else
static void spaces(Parser *p) {
    p->p += strspn(p->p, " \t\r\n");
}

static int take(Parser *p, const char *token) {
    size_t n = strlen(token);
    if (strncmp(p->p, token, n))
        return 0;
    p->p += n;
    return 1;
}

#endif
static int digit(char c) {
    return c >= '0' && c <= '9';
}
static int letter(char c) {
    return (c | 32) >= 'a' && (c | 32) <= 'z';
}

static long double checked(Parser *p, long double x, const char *at) {
    if (isnan(x))
        return fail(p, EXPR_DOMAIN, at);
    if (!isfinite(x) || fabsl(x) > DBL_MAX)
        return fail(p, EXPR_OVERFLOW, at);
    return x == 0 ? 0 : x;
}

#ifdef AULC_TOUCH_ASCII
/* Android uses the C number locale. Parsing begins at a digit or dot.
 * A variable next to zero must never be swallowed as a hex prefix. */
static long double literal(Parser *p) {
    const char *start = p->p;
    if (start[0] == '0' && (start[1] | 32) == 'x') {
        p->p++;
        return 0;
    }
    char *end;
    errno = 0;
    long double x = strtold(start, &end);
    if (end == start)
        return fail(p, EXPR_SYNTAX, start);
    if (!x && errno == ERANGE)
        return fail(p, EXPR_OVERFLOW, start);
    p->p = end;
    return checked(p, x, start);
}

#else
/* Pass strtold only a sequence of digits and a signed decimal exponent.
 * No locale-dependent radix, hexadecimal syntax, NaN or infinity is parsed. */
static long double literal(Parser *p) {
    const char *start = p->p;
    char digits[EXPR_MAX_BYTES + 16], *end = digits;
    int exp = 0, frac = 0;
    while (digit(*p->p))
        *end++ = *p->p++;
    if (take(p, ".")) {
        while (digit(*p->p)) {
            *end++ = *p->p++;
            ++frac;
        }
    }
    if (end == digits)
        return fail(p, EXPR_SYNTAX, start);
    if (*p->p == 'E' || *p->p == 'e') {
        const char *marker = p->p++;
        int negative = take(p, "-") || take(p, "−");
        if (!negative)
            take(p, "+");
        if (!digit(*p->p)) {
            if (*marker == 'E')
                return fail(p, EXPR_SYNTAX, p->p);
            p->p = marker; /* 2e denotes 2 × Euler's constant. */
        } else {
            while (digit(*p->p)) {
                if (exp < 10000)
                    exp = 10 * exp + (*p->p - '0');
                ++p->p;
            }
            if (negative)
                exp = -exp;
        }
    }
    snprintf(end, 16, "e%d", exp - frac);
    errno = 0;
    long double x = strtold(digits, NULL);
    if (!x && errno == ERANGE)
        return fail(p, EXPR_OVERFLOW, start);
    return checked(p, x, start);
}

#endif
static void number(char *out, long double x) {
    snprintf(out, 32, "%.15Lg", x);
#ifndef AULC_TOUCH_ASCII
    char *mark = out + strspn(out, "-0123456789");
    if (*mark && *mark != 'e' && *mark != '.') {
        char *rest = mark + strcspn(mark, "0123456789");
        memmove(mark + 1, rest, strlen(rest) + 1);
        *mark = '.';
    }
#endif
}

static void explain(Parser *p, int op, long double x, long double y, long double z, int pair) {
    char a[32], b[32], c[32], line[128];
    number(a, x);
    number(c, z);
    if (op <= POW || pair) {
        number(b, y);
        if (pair && op >= LOG)
            snprintf(line, sizeof line, "%s(%s, %s) = %s", names[op], a, b, c);
        else
            snprintf(line, sizeof line, x < 0 && op == POW ? "(%s) %s %s = %s" : "%s %s %s = %s", a,
                     names[op], b, c);
    } else if (op == FACT || op == PERCENT) {
        snprintf(line, sizeof line, "%s%s = %s", a, names[op], c);
    } else {
        snprintf(line, sizeof line, "%s(%s%s) = %s%s", names[op], a,
                 p->degrees && op >= SIN && op <= TAN ? "°" : "", c,
                 p->degrees && op >= ASIN && op <= ATAN ? "°" : "");
    }
    p->step(p->ctx, line);
}

static long double apply(Parser *p, const char *at, int op, long double x, long double y,
                         int pair) {
    long double z;
    if (p->err || p->syntax)
        return 0;
    if (((op == DIV || op == MOD) && !y) || (op == POW && !x && y < 0))
        return fail(p, EXPR_DIV_ZERO, at);
    switch (op) {
    case ADD:
    case SUB:
        z = op == ADD ? x + y : x - y;
        if (fabsl(z) <= 2 * LDBL_EPSILON * fabsl(x))
            z = 0;
        break;
    case MUL:
        z = x * y;
        break;
    case DIV:
        z = x / y;
        break;
    case GCD:
    case LCM:
    case NCR:
    case NPR: {
        if (x < 0 || y < 0 || x > 1e9L || y > 1e9L || truncl(x) != x || truncl(y) != y)
            return fail(p, EXPR_DOMAIN, at);
        int a = (int)x, b = (int)y;
        if (op == GCD || op == LCM) {
            while (b) {
                int r = a % b;
                a = b;
                b = r;
            }
            z = op == GCD ? a : (!a ? 0 : (x / a) * y);
        } else {
            if (b > a)
                return fail(p, EXPR_DOMAIN, at);
            if (op == NCR && b > a - b)
                b = a - b;
            z = 1;
            for (int i = 1; i <= b; i++) {
                z = z * (a - i + 1) / (op == NCR ? i : 1);
                if (z > DBL_MAX)
                    return fail(p, EXPR_OVERFLOW, at);
            }
        }
        break;
    }
    case MOD: {
        z = fmodl(x, y);
        long double eps = 2 * LDBL_EPSILON * fabsl(x);
        if (eps < fabsl(y) / 2 && (fabsl(z) <= eps || fabsl(y) - fabsl(z) <= eps))
            z = 0;
        break;
    }
    case POW:
        z = powl(x, y);
        break;
    case NEG:
        z = -x;
        break;
    case PERCENT:
        z = x / 100;
        break;
    case FACT:
        if (x < 0 || truncl(x) != x)
            return fail(p, EXPR_DOMAIN, at);
        if (x > 170)
            return fail(p, EXPR_OVERFLOW, at);
        z = 1;
        for (int i = 2; i <= (int)x; ++i)
            z *= i;
        break;
    case SIN:
    case COS:
    case TAN: {
        long double half = p->degrees ? 180 : pi;
        long double r = fabsl(fmodl(x, half));
        long double t = p->degrees ? fmodl(x, 360) * (pi / 180) : x;
        if (op == SIN)
            z = !r ? 0 : sinl(t);
        else if (op == COS)
            z = r == half / 2 ? 0 : cosl(t);
        else
            z = r == half / 2 ? NAN : !r ? 0 : tanl(t);
        break;
    }
    case ASIN:
        z = asinl(x);
        break;
    case ACOS:
        z = acosl(x);
        break;
    case ATAN:
        z = atanl(x);
        break;
    case LN:
        z = x > 0 ? logl(x) : NAN;
        break;
    case LOG:
        if (x <= 0 || (pair && (x == 1 || y <= 0)))
            return fail(p, EXPR_DOMAIN, at);
        z = pair ? logl(y) / logl(x) : log10l(x);
        break;
    case EXP:
        z = expl(x);
        break;
    case SQRT:
        z = sqrtl(x);
        break;
    case CBRT:
        z = cbrtl(x);
        break;
    default:
        z = fabsl(x);
        break;
    }
    if (p->degrees && op >= ASIN && op <= ATAN)
        z *= 180 / pi;
    z = checked(p, z, at);
    if (!p->err && p->step)
        explain(p, op, x, y, z, pair);
    return z;
}

/* Precedence climbing. The signed prefix binds below power, so the right
 * operand of a power can be signed without changing the meaning of -2^2. */
static long double parse(Parser *p, int minimum, int depth);

/* Evaluate a bounded expression in X, preserving the outer memory and
 * step callback. Nested sampling is rejected to bound work on the UI thread. */
static long double sample(Parser *p, int depth, int op, const char *at) {
    if (p->busy || !p->vars)
        return fail(p, p->busy ? EQ_TYPE : EXPR_DOMAIN, at);
    p->busy = 1;
    const char *body = p->p;
    int level = 0;
    while (*p->p && !(!level && *p->p == ',')) {
        level += (*p->p == '(') - (*p->p == ')');
        if (level < 0)
            break;
        p->p++;
    }
    const char *end = p->p;
    if (!take(p, ","))
        return fail(p, EXPR_SYNTAX, p->p);
    long double a = parse(p, 1, depth + 1), b = a;
    if (op != DIFF) {
        if (!take(p, ","))
            return fail(p, EXPR_SYNTAX, p->p);
        b = parse(p, 1, depth + 1);
    }
    if (!take(p, ")"))
        return fail(p, EXPR_SYNTAX, p->p);
    if (p->err)
        return 0;
    int n = 128;
    long double step = (b - a) / n, scale = step / 3;
    if (op == SUM) {
        if (a != truncl(a) || b != truncl(b) || b < a || b - a > 2047)
            return fail(p, EXPR_DOMAIN, at);
        n = (int)(b - a);
        step = scale = 1;
    } else if (op == DIFF) {
        long double h = 0.00001L * (1 + fabsl(a));
        n = 2;
        a -= h;
        step = h;
        scale = 1 / (2 * h);
    }
    long double total = 0, old = p->vars[0];
    Parser inner = *p;
    inner.step = NULL;
    for (int i = 0; i <= n; i++) {
        inner.p = body;
        p->vars[0] = a + step * i;
        long double v = parse(&inner, 1, depth + 1);
        if (inner.err || inner.p != end) {
            fail(p, inner.err ? inner.err : EXPR_SYNTAX, inner.err ? inner.bad : inner.p);
            break;
        }
        int weight = op == DIFF ? i - 1 : op == SUM || i == 0 || i == n ? 1 : i % 2 ? 4 : 2;
        total += weight * v;
    }
    p->vars[0] = old;
    p->busy = 0;
    p->order = 3;
    return checked(p, total * scale, at);
}

static long double atom(Parser *p, int depth) {
    const char *at = p->p;
    if (digit(*at) || *at == '.')
        return literal(p);
    if (*at >= 'X' && *at <= 'Z' && p->vars) {
        ++p->p;
        p->order = !(p->fixed & (1 << (*at - 'X')));
        return p->vars[*at - 'X'];
    }
    if (take(p, "+"))
        return parse(p, 3, depth + 1);
    if (take(p, "-") || take(p, "−"))
        return apply(p, at, NEG, parse(p, 3, depth + 1), 0, 0);
    /* Single-byte editor tokens cannot merge with adjacent function names,
     * or turn an Euler constant into the exponent in a decimal literal. */
    if (take(p, "#") || take(p, "π"))
        return pi;
    if (take(p, "&"))
        return checked(p, p->ans, at);
    if (take(p, "~"))
        return 2.718281828459045235360287471352662498L;
    if (take(p, "√"))
        return apply(p, at, SQRT, parse(p, 5, depth + 1), 0, 0);
    int op = -1;
    if (letter(*at)) {
        while (letter(*p->p))
            ++p->p;
#ifdef AULC_TOUCH_ASCII
        /* All function names in the editor are lower-case. Constants use
         * dedicated ASCII tokens, so only look up the callable names. */
        size_t len = (size_t)(p->p - at);
        if (len == 3 && !memcmp(at, "rem", 3))
            op = MOD;
        else
            for (int i = SIN; i <= SUM; ++i) {
                if (len < sizeof names[0] && !names[i][len] && !memcmp(at, names[i], len)) {
                    op = i;
                    break;
                }
            }
        if (op < 0)
            return fail(p, EXPR_SYNTAX, at);
#else
        for (int i = SIN; i <= ANS; ++i) {
            const char *s = at, *name = names[i];
            while (s < p->p && *name && (*s | 32) == *name)
                ++s, ++name;
            if (s == p->p && !*name) {
                op = i;
                break;
            }
        }
        if (p->p - at == 3 && (!memcmp(at, "mod", 3) || !memcmp(at, "rem", 3)))
            op = MOD;
        if (op < 0)
            return fail(p, EXPR_SYNTAX, at);
        if (op == PI)
            return pi;
        if (op == E)
            return 2.718281828459045235360287471352662498L;
        if (op == ANS)
            return checked(p, p->ans, at);
#endif
        spaces(p);
    }
    if (!take(p, "("))
        return fail(p, EXPR_SYNTAX, p->p);
    if (op >= DIFF && op <= SUM)
        return sample(p, depth, op, at);
    long double x = parse(p, 1, depth + 1), y = 0;
    int lhs = p->order;
    int two = op == MOD || (op >= FRAC && op <= LCM);
    int pair = (two || op == LOG) && take(p, ",");
    if (pair)
        y = parse(p, 1, depth + 1);
    if ((two && !pair) || !take(p, ")"))
        return fail(p, EXPR_SYNTAX, p->p);
    if (op >= 0)
        p->order = (op == FRAC && !p->order) ? lhs : (lhs || p->order ? 3 : 0);
    return op < 0 ? x : apply(p, at, op == FRAC ? DIV : op, x, y, pair);
}

static long double parse(Parser *p, int minimum, int depth) {
    spaces(p);
    if (depth > EXPR_MAX_DEPTH)
        return fail(p, EXPR_LIMIT, p->p);
    p->order = 0;
    long double x = atom(p, depth);
    while (!p->err) {
        const char *end = p->p;
        spaces(p);
        const char *at = p->p;
        int op, level;
        if (take(p, "+") || take(p, "-") || take(p, "−")) {
            op = *at == '+' ? ADD : SUB;
            level = 1;
        } else if (take(p, "*") || take(p, "×"))
            op = MUL, level = 2;
        else if (take(p, "/") || take(p, "÷"))
            op = DIV, level = 2;
        else if (take(p, "mod"))
            op = MOD, level = 2;
        else if (take(p, "^"))
            op = POW, level = 4;
        else if (take(p, "!") || take(p, "%"))
            op = *at == '!' ? FACT : PERCENT, level = 5;
        else if ((*at && strchr("(#&~", *at)) || letter(*at) ||
#ifndef AULC_TOUCH_ASCII
                 !strncmp(at, "π", 2) || !strncmp(at, "√", 3) ||
#endif
                 ((digit(*at) || *at == '.') && !digit(end[-1]) && end[-1] != '.'))
            op = MUL, level = 2;
        else
            break;
        if (level < minimum) {
            p->p = end;
            break;
        }
        long double y = 0;
        /* Track an upper bound on degree. A product such as XY must never
         * enter the linear solver even if it vanishes at all basis vectors. */
        int a = p->order;
        if (level < 5)
            y = parse(p, level + (op != POW), depth + 1);
        int b = p->order, d = 0;
        if (a || b) {
            if (op == ADD || op == SUB)
                d = a > b ? a : b;
            else if (op == MUL)
                d = a + b;
            else if ((op == DIV && !b) || op == PERCENT)
                d = a;
            else if (op == POW && !b && (y == 1 || y == 2))
                d = a * (int)y;
            else
                d = 3;
        }
        p->order = d > 3 ? 3 : d;
        x = apply(p, at, op, x, y, 0);
    }
    return x;
}

#include "equations.h"

/* Validate the complete token stream independently of any coordinate.
 * A domain error at one sample must not hide a subsequent syntax error. */
int expr_syntax(const char *s) {
    long double vars[3] = {0};
    Parser p = {.p = s, .vars = vars, .syntax = 1};
    if (!s || strlen(s) > EXPR_MAX_BYTES)
        return EXPR_LIMIT;
    parse(&p, 1, 0);
    return p.err ? p.err : *p.p ? EXPR_SYNTAX : EXPR_OK;
}

int expr_solve(const char *s, int degrees, long double ans, long double *out, size_t *error,
               long double vars[3], char answer[80], const Bindings *fixed) {
    if (error)
        *error = 0;
    if (!s || !out || !answer)
        return EXPR_SYNTAX;
    if (strlen(s) > EXPR_MAX_BYTES)
        return EXPR_LIMIT;
    Parser p = {.p = s, .degrees = degrees, .ans = ans, .fixed = fixed ? fixed->mask : 0};
    return equations(p, vars, out, answer, error, fixed);
}

int expr_calculate(const char *s, int degrees, long double ans, long double *out, size_t *error,
                   void (*step)(void *, const char *), void *ctx, long double vars[3],
                   char *answer) {
    if (error)
        *error = 0;
    if (!s || !out)
        return EXPR_SYNTAX;
    size_t n = 0;
    while (n < EXPR_MAX_BYTES && s[n])
        ++n;
    if (s[n]) {
        if (error)
            *error = n;
        return EXPR_LIMIT;
    }
    Parser p = {.p = s, .degrees = degrees, .ans = ans, .step = step, .ctx = ctx, .vars = vars};
    if (answer && strpbrk(s, "=;"))
        return equations(p, vars, out, answer, error, NULL);
    long double x = parse(&p, 1, 0);
    if (*p.p)
        fail(&p, EXPR_SYNTAX, p.p);
    if (p.err) {
        if (error)
            *error = (size_t)(p.bad - s);
    } else
        *out = x;
    return p.err;
}

int expr_eval(const char *s, int degrees, long double ans, long double *out, size_t *error,
              void (*step)(void *, const char *), void *ctx) {
    return expr_calculate(s, degrees, ans, out, error, step, ctx, NULL, NULL);
}
