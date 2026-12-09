#include "../abi.inc"
/* x0 cell, w1 remaining, x2 query, w4 first, w5 last, w6 capacity, x7 output. */
function aui_text_geometry
    cbz x0, .Lbad
    cbz x2, .Lbad
    cmp w1, 0
    b.le .Lbad
    ldp w3, w4, [x2]
    ldp w5, w6, [x2, 8]
    cmp w3, 2
    b.eq .Lhit
    ldr x7, [x2, 16]
    tbnz w6, 31, .Lbad
    cbz w6, 1f
    cbz x7, .Lbad
1:  cmp w3, 1
    b.eq .Lmeasure
    cmp w3, 3
    b.eq .Lcaret
    cmp w3, 4
    b.ne .Lbad
    mov w8, 0
    cmp w4, w5
    b.eq .Lcount
    csel w9, w4, w5, lt
    csel w5, w5, w4, lt
    mov w4, w9
.Lselection:
    ldp w9, w10, [x0]
    cmp w9, w10
    b.eq 1f
    csel w11, w9, w10, lt
    csel w12, w10, w9, lt
    cmp w12, w4
    b.le 1f
    cmp w11, w5
    b.ge 1f
    cmp w8, w6
    b.ge 2f
    ldp x9, x10, [x0, 8]
    stp x9, x10, [x7], 16
2:  add w8, w8, 1
1:  add x0, x0, 24
    subs w1, w1, 1
    b.ne .Lselection
.Lcount:
    mov w0, w8
    ret
.Lcaret:
    mov w8, -1
1:  ldp w9, w10, [x0]
    cmp w9, w4
    b.eq 2f
    cmp w10, w4
    b.ne 4f
    ldr w11, [x0, 16]
    b 3f
2:  mov w11, 0
3:  mov w8, 1
    cbz w6, .Lcount
    ldp w9, w10, [x0, 8]
    add w9, w9, w11
    ldr w11, [x0, 20]
    stp w9, w10, [x7]
    stp w8, w11, [x7, 8]
    cbz w5, .Lcount
4:  add x0, x0, 24
    subs w1, w1, 1
    b.ne 1b
    b .Lcount
.Lhit:
    mov w8, -1
    mov x6, -1
    sxtw x4, w4
1:  ldr w9, [x0, 12]
    ldr w10, [x0, 20]
    sub w9, w5, w9
    cmp w9, w10
    b.hs 2f
    ldp w9, w10, [x0]
    ldrsw x11, [x0, 8]
    sub x11, x11, x4
    neg x12, x11
    ldr w13, [x0, 16]
    cmp x12, x13
    b.hs 3f
    cmp w13, w12, lsl 1
    csel w8, w9, w10, ge
    b .Lcount
3:  cmp x11, 0
    cneg x12, x11, mi
    cmp x12, x6
    csel x6, x12, x6, lo
    csel w8, w9, w8, lo
    ldr w12, [x0, 16]
    adds x11, x11, x12
    cneg x12, x11, mi
    cmp x12, x6
    csel x6, x12, x6, lo
    csel w8, w10, w8, lo
2:  add x0, x0, 24
    subs w1, w1, 1
    b.ne 1b
    b .Lcount
.Lmeasure:
    mov w8, 1
    cbz w6, .Lcount
    ldp w3, w4, [x0, 8]
    mov w5, w3
    mov w6, w4
1:  ldp w9, w10, [x0, 8]
    ldp w11, w12, [x0, 16]
    cmp w9, w3
    csel w3, w9, w3, lt
    cmp w10, w4
    csel w4, w10, w4, lt
    add w9, w9, w11
    add w10, w10, w12
    cmp w9, w5
    csel w5, w9, w5, gt
    cmp w10, w6
    csel w6, w10, w6, gt
    add x0, x0, 24
    subs w1, w1, 1
    b.ne 1b
    sub w5, w5, w3
    sub w6, w6, w4
    stp w3, w4, [x7]
    stp w5, w6, [x7, 8]
    b .Lcount
.Lbad:
    mov w0, -1
    ret
endfunc aui_text_geometry
