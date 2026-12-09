/* Sample application model. No code in this file is part of libaui. */
#include "calc.h"
#include <float.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

enum { DIV_ZERO = 1, OVERFLOW = 2 };
#ifdef AULC_SCI
enum { DOMAIN = 3 };
#endif

static void copy_text(char *out, size_t size, const char *s) {
    if (!size) return;
    size_t len = strlen(s);
    if (len >= size) {
        len = size - 1;
        while (len && ((unsigned char)s[len] & 0xc0) == 0x80) --len;
    }
    memcpy(out, s, len);
    out[len] = 0;
}

static void number(char *out, long double x) {
    /* Only round for presentation. Retain the guard digits for the next key. */
    snprintf(out, 32, "%.15Lg", x == 0 ? 0.L : x);
    /* The application may have a non-C numeric locale. Keep the keypad radix
     * stable without changing the process locale. */
    char *mark = out + strspn(out, "-0123456789");
    if (*mark && *mark != 'e' && *mark != '.') {
        char *digits = mark + strcspn(mark, "0123456789");
        memmove(mark + 1, digits, strlen(digits) + 1);
        *mark = '.';
    }
}

void calc_display(const Calc *c, char *out, size_t n) {
    char text[32];
#ifdef AULC_SCI
    if (c->error == DOMAIN) {
        copy_text(out, n, "无效输入");
        return;
    }
#endif
    if (c->error) copy_text(out, n, c->error == DIV_ZERO ? "不能除以零" : "数值溢出");
    else if (*c->input) copy_text(out, n, c->input);
    else {
        number(text, c->value);
        copy_text(out, n, text);
    }
}

void calc_history(const Calc *c, char *out, size_t n) {
    copy_text(out, n, c->history);
}

static const char *symbol(char op) {
#ifdef AULC_SCI
    if (op == '^') return "^";
    if (op == 'm') return "mod";
#endif
    return op == '*' ? "×" : op == '/' ? "÷" : op == '-' ? "−" : "+";
}

static void pending_history(Calc *c) {
    char left[32];
    number(left, c->left);
    snprintf(c->history, sizeof c->history, "%s %s", left, symbol(c->pending));
}

static long double current(const Calc *c) {
    const char *p = c->input;
    if (!*p) return c->value;
    int negative = *p == '-';
    if (negative) ++p;
    long double digits = 0, scale = 1;
    int after = 0;
    for (; *p; ++p) {
        if (*p == '.') after = 1;
        else {
            digits = digits * 10 + (*p - '0');
            if (after) scale *= 10;
        }
    }
    return (negative ? -digits : digits) / scale;
}

static void enter(Calc *c, int ch) {
    if (!*c->input) {
        if (!c->pending) *c = (Calc){0};
        else pending_history(c);
        strcpy(c->input, "0");
    }
    char *s = c->input + (c->input[0] == '-');
    size_t len = strlen(s);
    if (ch == '.') {
        if (strchr(s, '.')) return;
    } else if (len == 1 && s[0] == '0') {
        len = 0;
    } else if (len - (strchr(s, '.') != NULL) - (s[0] == '0') >= 15) {
        return;
    }
    s[len] = (char)ch;
    s[len + 1] = 0;
    c->supplied = 1;
}

static void store(Calc *c, long double x) {
#ifdef AULC_SCI
    if (isnan(x)) c->error = DOMAIN;
    else
#endif
    if (!isfinite(x) || fabsl(x) > DBL_MAX) c->error = OVERFLOW;
    else c->value = x;
    *c->input = 0;
}

static void evaluate(Calc *c, long double a, char op, long double b) {
    char lhs[32], rhs[32];
    number(lhs, a);
    number(rhs, b);
    snprintf(c->history, sizeof c->history, "%s %s %s =", lhs, symbol(op), rhs);
    long double x;
#ifdef AULC_SCI
    if (op == '^') {
        if (a == 0 && b < 0) {
            c->error = DIV_ZERO;
            return;
        }
        x = powl(a, b);
    } else if (op == 'm') {
        if (b == 0) {
            c->error = DIV_ZERO;
            return;
        }
        x = fmodl(a, b);
        /* A decimal multiple can round to either side of the divisor. */
        long double noise = 2 * LDBL_EPSILON * fabsl(a);
        if (noise < fabsl(b) / 2 && (fabsl(x) <= noise || fabsl(b) - fabsl(x) <= noise))
            x = 0;
    } else
#endif
    if (op == '/') {
        if (b == 0) {
            c->error = DIV_ZERO;
            return;
        }
        x = a / b;
    } else if (op == '*') {
        x = a * b;
    } else {
        x = op == '+' ? a + b : a - b;
        /* Bound cancellation noise relative to the operands, not to 1. */
        if (fabsl(x) <= 2 * LDBL_EPSILON * fabsl(a)) x = 0;
    }
    store(c, x);
    c->right = b;
    c->repeat = op;
}

void calc_key(Calc *c, int ch) {
    int numeric = (ch >= '0' && ch <= '9') || ch == '.';
    if (ch == 'C' || (c->error && (numeric || ch == 'B'))) *c = (Calc){0};
    if (c->error || ch == 'C') return;
    if (numeric) {
        enter(c, ch);
        return;
    }
    if (ch == 'B') {
        size_t len = strlen(c->input);
        if (!len) return;
        c->input[--len] = 0;
        if (!len || (len == 1 && c->input[0] == '-')) strcpy(c->input, "0");
        return;
    }
    if (ch == '~') {
        char *s = c->input;
        if (*s == '-') memmove(s, s + 1, strlen(s));
        else if (*s) {
            memmove(s + 1, s, strlen(s) + 1);
            *s = '-';
        } else if ((c->pending && !c->supplied) || c->value == 0) {
            strcpy(s, "-0");
        } else {
            c->value = -c->value;
            if (c->pending) pending_history(c);
            else *c->history = 0;
        }
        c->repeat = 0;
        c->supplied = 1;
        return;
    }
    long double b = current(c);
    if (ch == '%') {
        char text[32];
        number(text, b);
        if (c->pending) {
            pending_history(c);
            size_t len = strlen(c->history);
            snprintf(c->history + len, sizeof c->history - len, " %s%%", text);
        } else snprintf(c->history, sizeof c->history, "%s%%", text);
        b /= 100;
        if (c->pending == '+' || c->pending == '-') b *= c->left;
        store(c, b);
        c->repeat = 0;
        c->supplied = 1;
        return;
    }
    if (ch != '=' && ch != '+' && ch != '-' && ch != '*' && ch != '/'
#ifdef AULC_SCI
        && ch != '^' && ch != 'm'
#endif
    ) return;
    if (c->pending && (c->supplied || ch == '='))
        evaluate(c, c->left, c->pending, b);
    else if (ch == '=' && c->repeat)
        evaluate(c, b, c->repeat, c->right);
    else store(c, b);
    if (c->error) return;
    c->supplied = 0;
    c->pending = 0;
    if (ch != '=') {
        c->pending = (char)ch;
        c->left = c->value;
        c->repeat = 0;
        pending_history(c);
    }
}

#ifdef AULC_SCI
void calc_science(Calc *c, int op, int degrees) {
    static const long double pi = 3.141592653589793238462643383279502884L;
    static const char names[][6] = {
        "sin", "cos", "tan", "asin", "acos", "atan", "log", "ln", "exp", "sqrt",
        "sqr", "", "1/", "fact", "π", "e", "abs", "cube", "cbrt"
    };
    if (c->error || op < SC_SIN || op > SC_MOD) return;
    if (op == SC_POW || op == SC_MOD) {
        calc_key(c, op == SC_POW ? '^' : 'm');
        return;
    }
    long double x = current(c), y;
    const char *name = names[op - SC_SIN];
    size_t pos = 0;
    if (c->pending) {
        pending_history(c);
        pos = strlen(c->history);
        c->history[pos++] = ' ';
    }
    char arg[32];
    number(arg, x);
    if (op == SC_PI || op == SC_E)
        strcpy(c->history + pos, name);
    else
        snprintf(c->history + pos, sizeof c->history - pos, "%s(%s%s)", name, arg,
                 degrees && op <= SC_TAN ? "°" : "");

    switch (op) {
    case SC_SIN: case SC_COS: case SC_TAN: {
        /* Handle exact quadrants, including poles, without an arbitrary
         * near-zero threshold that would suppress legitimate small angles. */
        long double half = degrees ? 180.L : pi;
        long double r = fabsl(fmodl(x, half));
        if (degrees) x = fmodl(x, 360.L) * (pi / 180);
        if (op == SC_SIN) y = r == 0 ? 0 : sinl(x);
        else if (op == SC_COS) y = r == half / 2 ? 0 : cosl(x);
        else y = r == half / 2 ? NAN : r == 0 ? 0 : tanl(x);
        break;
    }
    case SC_ASIN: y = asinl(x); break;
    case SC_ACOS: y = acosl(x); break;
    case SC_ATAN: y = atanl(x); break;
    case SC_LOG: y = x > 0 ? log10l(x) : NAN; break;
    case SC_LN: y = x > 0 ? logl(x) : NAN; break;
    case SC_EXP: y = expl(x); break;
    case SC_SQRT: y = sqrtl(x); break;
    case SC_SQUARE: y = x * x; break;
    case SC_RECIP:
        if (x == 0) {
            c->error = DIV_ZERO;
            return;
        }
        y = 1 / x;
        break;
    case SC_FACT:
        if (x < 0 || truncl(x) != x) y = NAN;
        else if (x > 170) y = INFINITY;
        else for (y = 1; x > 1; --x) y *= x;
        break;
    case SC_PI: y = pi; break;
    case SC_E: y = 2.718281828459045235360287471352662498L; break;
    case SC_ABS: y = fabsl(x); break;
    case SC_CUBE: y = x * x * x; break;
    default: y = cbrtl(x); break;
    }
    if (degrees && op >= SC_ASIN && op <= SC_ATAN) y *= 180 / pi;
    store(c, y);
    c->repeat = 0;
    c->supplied = 1;
}
#endif
