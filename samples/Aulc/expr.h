#ifndef AULC_EXPR_H
#define AULC_EXPR_H
#include <stddef.h>

enum { EXPR_MAX_BYTES = 4096, EXPR_MAX_DEPTH = 64 };
enum {
    EXPR_OK,
    EXPR_SYNTAX,
    EXPR_DIV_ZERO,
    EXPR_DOMAIN,
    EXPR_OVERFLOW,
    EXPR_LIMIT,
    EQ_NONE,
    EQ_MANY,
    EQ_TYPE,
    EQ_FIND,
    EQ_COUNT
};

typedef struct {
    int mask;
    long double value[3];
} Bindings;
/* Substitute selected variables into a single equation or system. An
 * underdetermined result returns EQ_MANY and its parameterized answer
 * without committing any arbitrary values to variable memory. */
int expr_solve(const char *s, int degrees, long double ans, long double *out, size_t *error,
               long double vars[3], char answer[80], const Bindings *fixed);

/* Decimal point is always '.'. degrees controls both trig and inverse trig.
 * A successful parse writes *out. On failure *out is unchanged and error,
 * if supplied, receives the zero-based UTF-8 byte offset (possibly at EOF).
 * Optional synchronous step lines are valid for the duration of the call to
 * step. Earlier steps may precede a later error. No heap or global state. */
int expr_syntax(const char *s);
int expr_eval(const char *s, int degrees, long double ans, long double *out, size_t *error,
              void (*step)(void *, const char *), void *ctx);
/* The interactive editor owns the variable snapshot and the formatted
 * answer. Changes are committed by the caller only on a confirmed result. */
int expr_calculate(const char *s, int degrees, long double ans, long double *out, size_t *error,
                   void (*step)(void *, const char *), void *ctx, long double vars[3],
                   char *answer);
#endif
