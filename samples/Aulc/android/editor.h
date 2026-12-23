/* Templates are always balanced, including while a field is blank. Only
 * positions before a complete token, a separator or a closing bracket are
 * legal. These are also the hit targets in the mathematical layout. */
#ifndef AULC_EDITOR_H
#define AULC_EDITOR_H
#include "formula.h"
#include <math.h>

enum {
    SHIFT,
    LEFT,
    UP,
    DOWN,
    RIGHT,
    FORMAT,
    FRACTION,
    ROOT,
    SQUARE,
    POWER,
    LOG10_KEY,
    LN_KEY,
    SINE,
    COSINE,
    TANGENT,
    PI_KEY,
    OPEN,
    CLOSE,
    SEVEN,
    EIGHT,
    NINE,
    DEL,
    AC,
    FOUR,
    FIVE,
    SIX,
    TIMES,
    OVER,
    ONE,
    TWO,
    THREE,
    PLUS,
    MINUS,
    ZERO,
    POINT,
    TEN,
    ANSWER,
    EQUAL,
    MODE,
    THEME,
    STEPS,
    PREV,
    NEXT,
    UNIT,
    INPUT,
    RESULT,
    VAR_X,
    VAR_Y,
    VAR_Z,
    EQ_SIGN,
    NEW_LINE,
    SOLVE,
    CALC,
    EQN,
    STAT,
    TABLE,
    GRAPH,
    BASE,
    AUX0,
    AUX1,
    AUX2,
    AUX3,
    AUX4,
    AUX5,
    AUX6,
    AUX7,
    PLOT,
    COUNT
};

typedef struct {
    Formula f;
    Program p;
    int prog, dark, shift, decimal, once;
    int mode, menu, panel, zoom, cursor, vertical, n, graph_error;
    double data[128];
    int binding;
    Expression system;
} Model;

static const char keys[][8] = {"SHIFT", "←",   "↑",   "↓",   "→",   "S⇔D",  "a/b", "√", "x²", "xⁿ",
                               "log",   "ln",  "sin", "cos", "tan", "π",    "(",   ")", "7",  "8",
                               "9",     "DEL", "AC",  "4",   "5",   "6",    "×",   "÷", "1",  "2",
                               "3",     "+",   "−",   "0",   ".",   "×10ⁿ", "Ans", "="};
static const char second[][9] = {"SHIFT", "⇤",  "↑",    "↓",   "⇥",     "S⇔D",   "x⁻¹",   "∛",
                                 "x³",    "x!", "logₐ", "eˣ",  "sin⁻¹", "cos⁻¹", "tan⁻¹", "e",
                                 "Abs",   "%",  "nCr",  "nPr", "mod",   "DEL",   "AC",    "gcd",
                                 "lcm",   "6",  "×",    "÷",   "d/dx",  "∫",     "Σ"};
static const char primary[][8] = {
    "frac(,)", "sqrt()", "^(2)", "^()", "log()", "ln()", "sin()", "cos()",  "tan()", "#", "()",
    "",        "7",      "8",    "9",   "",      "",     "4",     "5",      "6",     "*", "/",
    "1",       "2",      "3",    "+",   "-",     "0",    ".",     "*10^()", "&"};
static const char secondary[][8] = {
    "^(-1)",  "cbrt()", "^(3)", "!",      "log(,)", "exp()",   "asin()", "acos()", "atan()",
    "~",      "abs()",  "%",    "ncr(,)", "npr(,)", "rem(,)",  "",       "",       "gcd(,)",
    "lcm(,)", "6",      "*",    "/",      "d(,)",   "int(,,)", "sum(,,)"};

static int alpha_char(char c) {
    return c >= 'a' && c <= 'z';
}
static int numeric(char c) {
    return (c >= '0' && c <= '9') || c == '.';
}
static int back(const char *s, int k) {
    if (k && s[--k] == '(')
        while (k && (alpha_char(s[k - 1]) || s[k - 1] == '^'))
            --k;
    return k;
}
static int advance(const char *s, int k) {
    while (alpha_char(s[k]) || s[k] == '^')
        ++k;
    return k + !!s[k];
}
static int bracket(const char *s, int k, int dir) {
    int d = 0;
    for (; k >= 0 && s[k]; k += dir) {
        d += dir * ((s[k] == '(') - (s[k] == ')'));
        if (d < 0)
            break;
    }
    return k;
}
static int split_at(const char *s, int open) {
    int k = open + 1;
    for (; s[k] && s[k] != ')' && s[k] != ','; k++)
        if (s[k] == '(')
            k = bracket(s, k + 1, 1);
    return k;
}
/* Grab the last atomic operand, including postfix operators and powers.
 * A leading unary minus stays outside, just as for -2². */
static int operand(const char *s, int end) {
    int k = end;
    while (k) {
        char c = s[k - 1];
        if (c == '!' || c == '%') {
            --k;
            continue;
        }
        if (c == ')') {
            int l = bracket(s, k - 2, -1);
            k = back(s, l + 1);
            if (s[k] == '^')
                continue;
        } else if (numeric(c)) {
            while (k && numeric(s[k - 1]))
                --k;
        } else if (strchr("#&~XYZ", c))
            --k;
        break;
    }
    return k;
}
static void cut(char *s, int a, int b) {
    memmove(s + a, s + b, strlen(s + b) + 1);
}
static void erase(Formula *f) {
    int k = f->caret;
    if (!k)
        return;
    char *s = f->edit.input;
    char ch = s[k - 1];
    if (ch == ')') {
        f->caret = k - 1;
        return;
    }
    if (ch == '(' || ch == ',') {
        int l = bracket(s, k - 2, -1);
        if (ch == '(')
            l = k - 1;
        int start = back(s, l + 1), mid = split_at(s, l), end = bracket(s, l + 1, 1);
        if (s[start] == '^' && end > l + 1) {
            f->caret = start;
            return;
        }
        if (mid < end && split_at(s, mid) < end) {
            if (end != l + 3) {
                f->caret = ch == ',' ? k - 1 : start;
                return;
            }
            cut(s, start, end + 1);
            f->caret = start;
        } else {
            if (mid < end) {
                if (mid > l + 1 && end > mid + 1) {
                    f->caret = ch == ',' ? mid : start;
                    return;
                }
                cut(s, mid, mid + 1);
                --end;
            }
            cut(s, end, end + 1);
            cut(s, start, l + 1);
            f->caret = start + (ch == ',' && mid > l + 1 ? mid - l - 1 : 0);
        }
    } else {
        f->caret = k - 1;
        cut(s, k - 1, k);
    }
    if (!*s)
        f->edit.previous = f->ans;
}
static void insert(Formula *f, const char *t, int fraction) {
    char *s = f->edit.input;
    if (f->done) {
        strcpy(s, (fraction || strchr("+-*/^!%", *t)) ? "&" : "");
        f->caret = !!s[0];
        f->edit.previous = f->ans;
    }
    int k = f->caret, n = (int)strlen(s);
    if (*t == '*' && t[1] && (!k || strchr("(,+-*/=;", s[k - 1])))
        t++;
    int len = (int)strlen(t);
    /* Leaving an exponent and pressing power again binds the new exponent
     * to the entire power. Within the exponent it remains right associative. */
    if (strchr("^!%", t[0]) && k && s[k - 1] == ')') {
        int l = bracket(s, k - 2, -1);
        if (l > 0 && s[l - 1] == '^') {
            if (n + len + 2 >= (int)sizeof f->edit.input) {
                f->overflow = 1;
                return;
            }
            int a = operand(s, k);
            memmove(s + k + 2, s + k, (size_t)(n - k + 1));
            memmove(s + a + 1, s + a, (size_t)(k - a));
            s[a] = '(';
            s[k + 1] = ')';
            k += 2;
            n += 2;
        }
    }
    if (n + len >= (int)sizeof f->edit.input) {
        f->overflow = 1;
        return;
    }
    int start = fraction ? operand(s, k) : k;
    memmove(s + k + len, s + k, (size_t)(n - k + 1));
    if (start != k) {
        memmove(s + start + 5, s + start, (size_t)(k - start));
        memcpy(s + start, "frac(", 5);
        memcpy(s + k + 5, ",)", 2);
        f->caret = k + 6;
    } else {
        memcpy(s + k, t, len);
        f->caret = k + len;
        if (len >= 2 && t[len - 1] == ')') {
            if (t[len - 2] == '(')
                --f->caret;
            if (t[len - 2] == ',')
                f->caret = k + (int)(strchr(t, '(') - t) + 1;
        }
    }
}

/* Preserve the equation while the normal math editor captures a value.
 * The stored value applies to this expression only. */
static int can_bind(Model *m) {
    Formula *f = &m->f;
    if (m->prog || m->mode >= STAT || !f->equation || m->binding)
        return 0;
    return f->error == EQ_MANY || f->error == EQ_TYPE ||
           (f->edit.fixed.mask && (f->done || f->error)) ||
           ((f->error == EXPR_DIV_ZERO || f->error == EXPR_DOMAIN) &&
            strpbrk(f->edit.input, "XYZ"));
}
static void finish_bind(Model *m, int submit) {
    Formula *f = &m->f;
    if (submit) {
        if (!*f->edit.input || f->equation || f->error || f->overflow)
            return;
        int j = m->binding - 'X';
        m->system.fixed.mask |= 1 << j;
        m->system.fixed.value[j] = f->result;
    }
    f->edit = m->system;
    m->binding = m->shift = f->steps = f->overflow = f->recall = 0;
    f->caret = (int)strlen(f->edit.input);
    f->done = !submit;
    preview(f, 1);
    if (f->error)
        f->done = 0;
}
static void edit_key(Model *m, int i) {
    m->graph_error = 0;
    Formula *f = &m->f;
    char *s = f->edit.input;
    int k = f->caret, shift = m->shift;
    if (i == SHIFT) {
        m->shift ^= 1;
        return;
    }
    m->shift = 0;
    f->overflow = 0;
    if (i == FORMAT || i == RESULT) {
        m->decimal = !(m->decimal || m->once);
        m->once = 0;
        return;
    }
    m->once = 0;
    if (m->binding) {
        if (i == EQUAL || i == SOLVE || i == EQ_SIGN) {
            finish_bind(m, i != EQ_SIGN);
            return;
        }
        if (i == NEW_LINE)
            i = AC;
        if (i >= VAR_X && i <= VAR_Z)
            shift = 0;
    } else if (can_bind(m) && i >= VAR_X && i <= NEW_LINE) {
        if (i <= VAR_Z) {
            int ch = 'X' + i - VAR_X;
            if (!strchr(s, ch))
                return;
            m->binding = ch;
            m->system = f->edit;
            formula_action(f, 'C', NULL, 0);
            return;
        }
        f->edit.fixed.mask = 0;
        f->done = 0;
        preview(f, i == NEW_LINE);
        return;
    }
    if (i == SOLVE && *s && !strpbrk(s, "=;") && strpbrk(s, "XYZ")) {
        f->caret = (int)strlen(s);
        f->done = 0;
        insert(f, "=0", 0);
        if (f->overflow)
            return;
    }
    if (i == EQUAL || i == SOLVE) {
        m->once = shift;
        formula_action(f, '=', NULL, 0);
        if (f->error) {
            if (f->error == EXPR_DIV_ZERO && s[f->caret] == 'f')
                f->caret = bracket(s, f->caret + 5, 1);
            while (f->caret > 0 && (alpha_char(s[f->caret - 1]) || s[f->caret - 1] == '^'))
                f->caret--;
        }
        return;
    }
    if (i == AC || i == UNIT) {
        formula_action(f, i == AC ? 'C' : 'R', NULL, 0);
        return;
    }
    int l = bracket(s, k - 1, -1);
    if (i == UP || i == DOWN) {
        while (l >= 0) {
            int prev = l, mid = split_at(s, l);
            while (mid < k && s[mid] == ',') {
                prev = mid;
                mid = split_at(s, mid);
            }
            if (i == DOWN ? s[mid] == ',' : prev != l) {
                f->caret = i == DOWN ? mid + 1 : prev;
                f->done = 0;
                return;
            }
            l = bracket(s, l - 1, -1);
        }
        if (m->binding)
            return;
        if (f->done && i == UP && f->count > 1) {
            f->draft = f->edit;
            f->recall = 1;
        }
        formula_action(f, i == UP ? 0xff52 : 0xff54, NULL, 0);
        return;
    }
    if (i == LEFT || i == RIGHT || (i == CLOSE && !shift)) {
        if (i == LEFT)
            f->caret = shift ? (l < 0 ? 0 : back(s, l + 1)) : back(s, k);
        else if (shift || i == CLOSE) {
            int end = bracket(s, k, 1);
            if (i == CLOSE && l >= 0) {
                int mid = split_at(s, k - 1);
                if (mid >= k && s[mid] == ',')
                    end = mid;
            }
            f->caret = end + !!s[end];
        } else
            f->caret = advance(s, k);
    } else {
        f->recall = 0;
        f->edit.fixed.mask = 0;
        if (i == DEL)
            erase(f);
        else if (i >= VAR_X && i <= NEW_LINE) {
            if (shift && i <= VAR_Z && !f->error && (!f->equation || f->done)) {
                f->vars[i - VAR_X] = f->ans = f->result;
                f->done = 1;
                snprintf(f->output, sizeof f->output, "%c=%.15Lg", 'X' + i - VAR_X, f->result);
                f->equation = 1;
                return;
            }
            if (i >= EQ_SIGN) {
                if (i == NEW_LINE && strchr(s, ';') && strchr(strchr(s, ';') + 1, ';'))
                    return;
                f->done = 0;
                if (l >= 0)
                    f->caret += strcspn(s + k, ";");
                if (i == EQ_SIGN) {
                    int a = f->caret;
                    while (a && s[a - 1] != ';')
                        --a;
                    if (s[a + strcspn(s + a, "=;")] == '=')
                        return;
                }
            }
            insert(f, (const char *[]){"X", "Y", "Z", "=", ";"}[i - VAR_X], 0);
        } else if (i >= FRACTION && i < EQUAL) {
            const char *t = shift && i <= THREE ? secondary[i - FRACTION] : primary[i - FRACTION];
            insert(f, t, i == FRACTION && !shift);
        }
    }
    f->done = f->steps = f->first = 0;
    preview(f, 0);
}
#endif
