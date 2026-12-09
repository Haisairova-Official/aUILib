#ifndef AULC_CALC_H
#define AULC_CALC_H

#include <stddef.h>

/* Zero-initialize one model per calculator. All buffers are caller-owned.
 * Up to 15 digits may be entered, plus the sign, decimal point and initial 0. */
typedef struct {
    long double value, left, right;
    char input[20], history[80];
    char pending, repeat;
    unsigned char error, supplied;
} Calc;

/* The model evaluates immediately, from left to right. Keys are 0-9, '.', '+',
 * '-', '*', '/', '=', '%', '~' (change sign), 'B' (backspace), 'C' (clear). */
void calc_key(Calc *c, int ch);
void calc_display(const Calc *c, char *out, size_t n);
void calc_history(const Calc *c, char *out, size_t n);

#ifdef AULC_SCI
enum {
    SC_SIN = 256, SC_COS, SC_TAN, SC_ASIN, SC_ACOS, SC_ATAN, SC_LOG, SC_LN,
    SC_EXP, SC_SQRT, SC_SQUARE, SC_POW, SC_RECIP, SC_FACT, SC_PI, SC_E,
    SC_ABS, SC_CUBE, SC_CBRT, SC_MOD
};
/* POW and MOD wait for a second operand. All other operations are immediate.
 * degrees selects degree input for trig and degree output for inverse trig. */
void calc_science(Calc *c, int op, int degrees);
#endif

#endif
