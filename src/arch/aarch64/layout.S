#include "abi.inc"
#if !defined(AUI_SELECT) || defined(AUI_USE_BOX)
/* Validate all slots before publishing the first result. */
function aui_box
    mov w3, 16384
    sub w6, w2, 1
    cmp w6, w3
    b.hs .Lbad
    ldp w4, w5, [x0, 16]
    cmp w4, w3
    ccmp w5, 1, 2, ls
    b.hi .Lbad
    add x10, x0, x5, lsl 2
    ldr w7, [x10, 8]
    cmp w7, w3
    b.hi .Lbad
    msub w6, w4, w6, w7
    tbnz w6, 31, .Lbad
    mov w7, 0
    mov w8, w2
    mov x9, x1
.Lmeasure:
    ldp w11, w12, [x9], 24
    cmp w11, w6
    ccmp w12, w3, 2, ls
    b.hi .Lbad
    sub w6, w6, w11
    add w7, w7, w12
    subs w8, w8, 1
    b.ne .Lmeasure
    ldr w9, [x10]
    ldp x14, x15, [x0]
    add x10, x1, x5, lsl 2
.Lplace:
    stp x14, x15, [x1, 8]
    str w9, [x10, 8]
    ldp w11, w12, [x1], 24
    /* UDIV yields zero for an all-zero remaining weight. */
    mul w13, w6, w12
    udiv w13, w13, w7
    sub w6, w6, w13
    sub w7, w7, w12
    add w11, w11, w13
    str w11, [x10, 16]
    add x10, x10, 24
    add w9, w9, w4
    add w9, w9, w11
    subs w2, w2, 1
    b.ne .Lplace
    mov w0, 1
    ret
.Lbad:
    mov w0, 0
    ret
endfunc aui_box
#endif

#if !defined(AUI_SELECT) || defined(AUI_USE_GRID)
/* All cells get the quotient. The first remainder cells get one more. */
.macro cell origin,extent,count,index
    add \extent, \extent, w5
    udiv w13, \extent, \count
    cmp w13, w5
    b.lo .Linvalid
    msub w14, w13, \count, \extent
    madd \origin, w13, \index, \origin
    cmp \index, w14
    csel w14, \index, w14, lo
    cinc \extent, w13, lo
    add \origin, \origin, w14
    sub \extent, \extent, w5
.endm
function aui_grid_cell
    ldp w3, w4, [x0, 16]
    ldr w5, [x0, 24]
    mov w6, 16384
    sub w7, w3, 1
    sub w8, w4, 1
    cmp w7, w6
    ccmp w8, w6, 2, lo
    b.hs .Linvalid
    udiv w8, w1, w3
    cmp w8, w4
    b.hs .Linvalid
    msub w7, w8, w3, w1
    ldp w9, w10, [x0]
    ldp w11, w12, [x0, 8]
    cmp w5, w6
    ccmp w11, w6, 2, ls
    ccmp w12, w6, 2, ls
    b.hi .Linvalid
    cell w9, w11, w3, w7
    cell w10, w12, w4, w8
    stp w9, w10, [x2]
    stp w11, w12, [x2, 8]
    mov w0, 1
    ret
.Linvalid:
    mov w0, 0
    ret
endfunc aui_grid_cell
#endif
