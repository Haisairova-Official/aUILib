#include "../abi.inc"
/* Only layout coordinates are written. Validate every width and supplied
 * break flag first so even a malformed last cell cannot leave a partial edit. */
function aui_soft_wrap
    cbz x3, .Lbad
    ldp w4, w5, [x3]
    sub w6, w4, 1
    cmp w6, 16384
    b.hs .Lbad
    sub w6, w5, 1
    cmp w6, 16384
    b.hs .Lbad
    tbnz w1, 31, .Lbad
    cbz w1, .Lzero
    cbz x0, .Lbad
    umull x6, w1, w5
    lsr x6, x6, 31
    cbnz x6, .Lbad
    mov x6, x0
    mov w7, 0
1:  ldr w8, [x6, 16]
    cmp w8, 16384
    b.hi .Lbad
    cbz x2, 2f
    ldr w8, [x2, x7, lsl 2]
    cmp w8, 2
    b.hi .Lbad
2:  add x6, x6, 24
    add w7, w7, 1
    cmp w7, w1
    b.lo 1b
    mov w6, 0                    /* next unplaced index */
    mov w7, 0                    /* lines */
    mov w8, 0                    /* y */
.Lline:
    mov x9, x0
    mov w10, w6
    mov w11, w6                   /* last legal break */
    mov w12, 0
.Lscan:
    ldr w13, [x9, 16]
    add w12, w12, w13
    cmp w12, w4
    b.hi .Loverflow
    add x9, x9, 24
    mov w13, w10
    add w10, w10, 1
    cmp w10, w1
    b.eq .Lplace
    cbz x2, .Lscan
    ldr w13, [x2, x13, lsl 2]
    cmp w13, 2
    b.eq .Lplace
    cmp w13, 1
    csel w11, w10, w11, eq
    b .Lscan
.Loverflow:
    cmp w10, w6
    b.ne 1f
    add w10, w10, 1               /* oversized first cell */
    b .Lplace
1:  cmp w11, w6
    csel w10, w11, w10, hi
.Lplace:
    mov w12, 0
1:  stp w12, w8, [x0, 8]
    ldr w13, [x0, 16]
    str w5, [x0, 20]
    add w12, w12, w13
    add x0, x0, 24
    add w6, w6, 1
    cmp w6, w10
    b.lo 1b
    add w8, w8, w5
    add w7, w7, 1
    cmp w6, w1
    b.lo .Lline
    mov w0, w7
    ret
.Lzero:
    mov w0, 0
    ret
.Lbad:
    mov w0, -1
    ret
endfunc aui_soft_wrap
