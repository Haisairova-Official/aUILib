#include "../abi.inc"
/* Clip a signed origin plus positive extent in 64 bits. Positive sums fit
 * an unsigned 32-bit comparison even for INT_MAX + INT_MAX. */
.macro clip offset, bound, lo, hi
    ldrsw x\lo, [x4, \offset]
    ldrsw x\hi, [x4, \offset+8]
    cmp w\hi, 0
    b.le .Ltake
    cmp w\lo, \bound
    b.ge .Ltake
    adds x\hi, x\hi, x\lo
    b.le .Ltake
    cmp w\lo, 0
    csel w\lo, w\lo, wzr, gt
    cmp w\hi, \bound
    csel w\hi, w\hi, \bound, lo
.endm

function aui_damage
    cbz x0, .Lbad
    cbz x5, .Lbad
    cmp w1, 1
    b.hi .Lbad
    sub w6, w2, 1
    cmp w6, 16384
    b.hs .Lbad
    sub w6, w3, 1
    cmp w6, 16384
    b.hs .Lbad
    add x7, x0, 8
    lsl w6, w1, 4
    add x6, x7, x6
    cbz x4, .Lfull
    ldp w8, w9, [x0]
    cmp w8, w2
    ccmp w9, w3, 0, eq
    b.ne .Lfull
    clip 0, w2, 8, 10
    clip 4, w3, 9, 11
    mov w16, 2
.Lmerge:
    ldp w12, w13, [x7]
    ldp w14, w15, [x7, 8]
    cmp w12, w8
    csel w12, w12, w8, lo
    cmp w13, w9
    csel w13, w13, w9, lo
    cmp w14, w10
    csel w14, w14, w10, hi
    cmp w15, w11
    csel w15, w15, w11, hi
    stp w12, w13, [x7]
    stp w14, w15, [x7, 8]
    add x7, x7, 16
    subs w16, w16, 1
    b.ne .Lmerge
    b .Ltake
.Lfull:
    stp w2, w3, [x0]
    stp wzr, wzr, [x7]
    stp w2, w3, [x7, 8]
    stp wzr, wzr, [x7, 16]
    stp w2, w3, [x7, 24]
.Ltake:
    ldp w8, w9, [x6]
    ldp w10, w11, [x6, 8]
    /* Restore only the selected slot to the empty union identity. */
    stp w2, w3, [x6]
    stp wzr, wzr, [x6, 8]
    cbz w10, .Lempty
    sub w10, w10, w8
    sub w11, w11, w9
    stp w8, w9, [x5]
    stp w10, w11, [x5, 8]
    mov w0, 1
    ret
.Lempty:
    stp wzr, wzr, [x5]
    stp wzr, wzr, [x5, 8]
    mov w0, 0
    ret
.Lbad:
    mov w0, -1
    ret
endfunc aui_damage
