#ifndef AULC_EXPR_H
#define AULC_EXPR_H
#include <stddef.h>

enum { EXPR_MAX_BYTES = 4096, EXPR_MAX_DEPTH = 64 };
enum {
    EXPR_OK, EXPR_SYNTAX, EXPR_DIV_ZERO, EXPR_DOMAIN, EXPR_OVERFLOW, EXPR_LIMIT
};

/* Decimal point is always '.'. degrees controls both trig and inverse trig.
 * A successful parse writes *out. On failure *out is unchanged and error,
 * if supplied, receives the zero-based UTF-8 byte offset (possibly at EOF).
 * Optional synchronous step lines are valid for the duration of the call to
 * step. Earlier steps may precede a later error. No heap or global state. */
int expr_eval(const char *s, int degrees, long double ans, long double *out,
              size_t *error, void (*step)(void *, const char *), void *ctx);
#endif
