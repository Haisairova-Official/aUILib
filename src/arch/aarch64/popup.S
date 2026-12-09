#include "abi.inc"
function aui_popup
    tbnz w3, 31, .Lbad
    ldp w4, w5, [x0]
    ldp w6, w7, [x0, 8]
    ldp w8, w9, [x2, 8]
    cmp w8, w6
    csel w8, w8, w6, le
    cmp w8, 0
    ccmp w9, 0, 4, gt
    ccmp w7, 0, 4, gt
    b.le .Lbad
    ldp w10, w11, [x1]
    ldr w12, [x1, 12]
    add w6, w6, w4
    sub w6, w6, w8
    cmp w10, w6
    csel w10, w10, w6, le
    cmp w10, w4
    csel w10, w10, w4, ge
    /* Prefer below if it fits, otherwise choose the larger side. */
    sub w13, w11, w3
    add w11, w11, w12
    add w11, w11, w3
    cmp w11, w5
    csel w11, w11, w5, ge
    add w7, w7, w5
    cmp w13, w7
    csel w13, w13, w7, le
    sub w7, w7, w11
    mov w0, 1
    cmp w7, w9
    b.ge .Lstore
    sub w5, w13, w5
    cmp w7, w5
    b.lt .Labove
    mov w9, w7
    b .Lstore
.Labove:
    mov w0, -1
    cmp w9, w5
    csel w9, w9, w5, le
    sub w11, w13, w9
.Lstore:
    cmp w9, 0
    b.le .Lbad
    stp w10, w11, [x2]
    stp w8, w9, [x2, 8]
    ret
.Lbad:
    mov w0, 0
    ret
endfunc aui_popup
