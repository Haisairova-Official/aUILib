/* Aulc application code. No floating-point conversions or UI dependencies. */
#include "programmer.h"
#include <stdio.h>
#include <string.h>

enum { ENTRY, WAIT, RESULT, UNARY, DIV_ZERO };
static const unsigned char bases[] = {16, 10, 8, 2};

int prog_base(const Program *p) { return p->base ? p->base : 10; }
int prog_width(const Program *p) { return p->width ? p->width : 64; }
uint64_t prog_value(const Program *p) { return p->value; }
int prog_error(const Program *p) { return p->state == DIV_ZERO; }

static uint64_t mask(const Program *p) {
    return UINT64_MAX >> (64 - prog_width(p));
}

static char *digits(char buf[65], uint64_t x, int base) {
    char *s = buf + 64;
    *s = 0;
    do {
        *--s = "0123456789ABCDEF"[x % base];
        x /= base;
    } while (x);
    return s;
}

void prog_format(const Program *p, int base, char *out, size_t n) {
    if (!n) return;
    if (prog_error(p)) {
        static const char message[] = "不能除以零";
        if (n >= sizeof message) memcpy(out, message, sizeof message);
        else *out = 0; /* Never split a UTF-8 character. */
        return;
    }
    if (base >= PROG_HEX && base <= PROG_BIN) base = bases[base - PROG_HEX];
    if (base != 2 && base != 8 && base != 10 && base != 16) base = prog_base(p);
    char buf[65];
    snprintf(out, n, "%s", digits(buf, p->value, base));
}

void prog_history(const Program *p, char *out, size_t n) {
    if (!n) return;
    if (!p->op) { *out = 0; return; }
    char a[65], b[65], op[] = {(char)p->op, 0};
    const char *name = p->op == '&' ? "AND" : p->op == '|' ? "OR" : p->op == '^' ? "XOR" : op;
    int base = prog_base(p);
    char *left = digits(a, p->left, base);
    if (p->state == RESULT || prog_error(p))
        snprintf(out, n, "%s %s %s =", left, name, digits(b, p->right, base));
    else
        snprintf(out, n, "%s %s", left, name);
}

static void clear(Program *p) {
    *p = (Program){.base = p->base, .width = p->width};
}

void prog_toggle(Program *p, int bit) {
    if (bit < 0 || bit >= prog_width(p)) return;
    if (prog_error(p)) clear(p);
    if (p->state == RESULT) p->op = 0;
    if (p->state == WAIT) p->value = 0;
    p->value ^= UINT64_C(1) << bit;
    p->state = ENTRY;
}

static void evaluate(Program *p) {
    uint64_t a = p->left, b = p->right;
    if (!b && (p->op == '/' || p->op == '%')) {
        p->state = DIV_ZERO;
        p->value = 0;
        return;
    }
    switch (p->op) {
    case '+': a += b; break;
    case '-': a -= b; break;
    case '*': a *= b; break;
    case '/': a /= b; break;
    case '%': a %= b; break;
    case '&': a &= b; break;
    case '|': a |= b; break;
    case '^': a ^= b; break;
    }
    p->value = a & mask(p);
    p->state = RESULT;
}

void prog_key(Program *p, int key) {
    if (key >= PROG_HEX && key <= PROG_BIN) {
        p->base = bases[key - PROG_HEX];
        return;
    }
    if (key >= PROG_8 && key <= PROG_64) {
        p->width = 8 << (key - PROG_8);
        p->value &= mask(p);
        p->left &= mask(p);
        p->right &= mask(p);
        return;
    }
    if (key == PROG_CLEAR || (key == PROG_BACK && prog_error(p))) {
        clear(p);
        return;
    }
    if (key >= 'a' && key <= 'f') key -= 'a' - 'A';
    if ((key >= '0' && key <= '9') || (key >= 'A' && key <= 'F')) {
        int digit = key <= '9' ? key - '0' : key - 'A' + 10;
        if (digit >= prog_base(p)) return;
        if (prog_error(p) || p->state == RESULT) clear(p);
        if (p->state != ENTRY) p->value = 0;
        p->value = (p->value * prog_base(p) + digit) & mask(p);
        p->state = ENTRY;
        return;
    }
    if (prog_error(p)) return;
    if (key == PROG_BACK) {
        if (p->state == ENTRY) p->value /= prog_base(p);
        return;
    }
    if (key == '~' || key == '_' || key == '<' || key == '>') {
        if (p->state == RESULT) p->op = 0;
        uint64_t x = p->value;
        p->value = (key == '~' ? ~x : key == '_' ? -x : key == '<' ? x << 1 : x >> 1) & mask(p);
        p->state = UNARY;
        return;
    }
    if (key <= 0 || key > 127 || !strchr("+-*/%&|^=", key)) return;
    if (p->op && (key == '=' || (p->state != WAIT && p->state != RESULT))) {
        if (p->state == RESULT) p->left = p->value;
        else p->right = p->value;
        evaluate(p);
        if (prog_error(p)) return;
    }
    if (key == '=') {
        p->state = RESULT;
    } else {
        p->left = p->value;
        p->op = (unsigned char)key;
        p->state = WAIT;
    }
}
