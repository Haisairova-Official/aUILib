#include "../abi.inc"
/* Two identical line scans. First pass checks both extents, second publishes
 * rectangles. Lanes 4..7 are logical main/cross extents and origins. */
function aui_flex
    stp x19, x20, [sp, -48]!
    stp x21, x22, [sp, 16]
    stp x23, x24, [sp, 32]
    cbz x0, .Lbad
    cbz x1, .Lbad
    sub w9, w2, 1
    cmp w9, 16384
    b.hs .Lbad
    mov w10, 48
    umaddl x2, w2, w10, x1
    ldp w3, w23, [x0, 24]
    orr w9, w3, w23
    cmp w9, 1
    b.hi .Lbad
    ldp w22, w24, [x0, 16]
    cmp w22, 16384
    b.hi .Lbad
    cmp w24, 16384
    b.hi .Lbad
    eor w9, w3, 1
    ldr w6, [x0, x3, lsl 2]
    ldr w7, [x0, x9, lsl 2]
    add w10, w6, 16384
    cmp w10, 32768
    b.hi .Lbad
    add w10, w7, 16384
    cmp w10, 32768
    b.hi .Lbad
    add x10, x0, 8
    ldr w4, [x10, x3, lsl 2]
    ldr w5, [x10, x9, lsl 2]
    cmp w4, 16384
    b.hi .Lbad
    cmp w5, 16384
    b.hi .Lbad
    mov x11, x1
.Lvalidate:
    ldp w9, w10, [x11]
    cmp w9, w10
    b.hi .Lbad
    mov x9, 4
1:  ldr w10, [x11, x9]
    cmp w10, 16384
    b.hi .Lbad
    add x9, x9, 4
    cmp x9, 32
    b.lo 1b
    add x11, x11, 48
    cmp x11, x2
    b.lo .Lvalidate
    mov w8, 0
.Lpass:
    mov w9, 0
    mov w10, 0
    mov x11, x1
.Lline:
    mov x12, x11
    mov w13, 0
    mov w14, 0
    mov w15, 0
    mov w16, 0
.Lscan:
    ldp w17, w19, [x12, 16]
    add w19, w17, w19
    cmp x12, x11
    b.eq 1f
    add w19, w19, w22
    cbz w23, 1f
    ldr w17, [x12, 4]
    add w17, w17, w19
    add w17, w17, w14
    cmp w17, w4
    b.hi .Lendline
1:  ldp w17, w20, [x12]
    add w13, w13, w19
    add w13, w13, w17
    add w14, w14, w19
    add w14, w14, w20
    ldp w17, w20, [x12, 8]
    add w15, w15, w17
    ldp w17, w19, [x12, 24]
    add w17, w17, w19
    add w17, w17, w20
    cmp w17, w16
    csel w16, w17, w16, hi
    add x12, x12, 48
    cmp x12, x2
    b.lo .Lscan
.Lendline:
    cmp w13, w4
    b.hi .Lbad
    add w17, w9, w16
    cmp w17, w5
    b.hi .Lbad
    add w16, w9, w7
    add w9, w17, w24
    add w10, w10, 1
    cbz w8, .Ladvance
    /* Choose minimum plus a weighted share of available slack, or
     * natural plus a weighted share of surplus. */
    cmp w4, w14
    b.lo 1f
    sub w13, w4, w14
    mov w14, w15
    mov x15, 4
    b 2f
1:  sub w14, w14, w13
    sub w13, w4, w13
    mov x15, 0
2:  mov w17, w6
.Lplace:
    ldr w19, [x11, 16]
    add w17, w17, w19
    ldr w19, [x11, x15]
    ldr w20, [x11, 8]
    cbnz x15, 1f
    ldr w20, [x11, 4]
    sub w20, w20, w19
1:  mul w21, w13, w20
    udiv w21, w21, w14            /* zero when no positive weights remain */
    sub w13, w13, w21
    sub w14, w14, w20
    add w19, w19, w21
    ldr w20, [x11, 24]
    add w20, w20, w16
    ldr w21, [x11, 12]
    cbnz w3, .Lcolumn
    stp w17, w20, [x11, 32]
    stp w19, w21, [x11, 40]
    b 2f
.Lcolumn:
    stp w20, w17, [x11, 32]
    stp w21, w19, [x11, 40]
2:  ldr w20, [x11, 20]
    add w17, w17, w19
    add w17, w17, w20
    add w17, w17, w22
    add x11, x11, 48
    cmp x11, x12
    b.lo .Lplace
.Ladvance:
    mov x11, x12
    cmp x11, x2
    b.lo .Lline
    cbnz w8, .Lok
    mov w8, 1
    b .Lpass
.Lok:
    mov w0, w10
    b .Ldone
.Lbad:
    mov w0, 0
.Ldone:
    ldp x23, x24, [sp, 32]
    ldp x21, x22, [sp, 16]
    ldp x19, x20, [sp], 48
    ret
endfunc aui_flex
