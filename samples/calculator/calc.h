#ifndef TEA_SAMPLE_CALC_H
#define TEA_SAMPLE_CALC_H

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

#endif
