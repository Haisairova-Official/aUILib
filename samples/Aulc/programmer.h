#ifndef AULC_PROGRAMMER_H
#define AULC_PROGRAMMER_H

#include <stddef.h>
#include <stdint.h>

enum {
    PROG_CLEAR = 256, PROG_BACK, PROG_HEX, PROG_DEC, PROG_OCT, PROG_BIN,
    PROG_8, PROG_16, PROG_32, PROG_64
};

/* Zero initializes unsigned DEC 64. Entry, operations and narrowing discard
 * bits above the chosen width. Widening zero-extends. Clear keeps both modes.
 * Binary operators evaluate left-to-right; '=' repeats the last operation.
 * '<' and '>' shift one bit, '~' complements, '_' negates modulo 2^width. */
typedef struct Program {
    uint64_t value, left, right;
    unsigned char base, width, op, state;
} Program;

void prog_key(Program *p, int key);
void prog_toggle(Program *p, int bit); /* zero-based, least significant first */
int prog_base(const Program *p);
int prog_width(const Program *p);
uint64_t prog_value(const Program *p);
int prog_error(const Program *p);

/* Pass 2, 8, 10, 16, a base key or 0 for the current base. A full binary
 * value needs 65 bytes including NUL. Allow 136 bytes for binary history. */
void prog_format(const Program *p, int base, char *out, size_t n);
void prog_history(const Program *p, char *out, size_t n);

#endif
