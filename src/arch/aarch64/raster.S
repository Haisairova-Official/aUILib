/* Scalar edge coverage in half-pixel units. Keep local coordinates after
 * clipping so a clipped corner has exactly the same coverage as before. */
#include "abi.inc"
function aui_round
    cbz x0, .Ldone
    cbz x1, .Ldone
    lsr w11, w3, #24
    cbz w11, .Ldone
    ldp w4, w5, [x1, #8]
    cmp w4, #0
    b.le .Ldone
    cmp w5, #0
    b.le .Ldone
    ldp w7, w9, [x0, #8]
    cmp w7, #0
    b.le .Ldone
    cmp w9, #0
    b.le .Ldone
    ldr w16, [x0, #16]
    cmp w16, w7
    b.lt .Ldone
    ldr x0, [x0]
    cbz x0, .Ldone
    ldp w14, w15, [x1]
    sub w7, w7, w14
    sub w9, w9, w15
    cmp w7, w4
    csel w7, w7, w4, lt
    cmp w9, w5
    csel w9, w9, w5, lt
    negs w6, w14
    csel w6, w6, wzr, gt
    negs w8, w15
    csel w8, w8, wzr, gt
    cmp w6, w7
    b.ge .Ldone
    cmp w8, w9
    b.ge .Ldone
    add x0, x0, w14, sxtw #2
    lsl x1, x16, #2
    add w15, w15, w8
    madd x0, x1, x15, x0

    cmp w4, w5
    csel w14, w4, w5, lt
    lsr w14, w14, #1
    cmp w2, w14
    csel w2, w2, w14, lt
    cmp w2, #0
    csel w2, w2, wzr, gt
    lsl w2, w2, #1
    sub w17, w2, #1
    mul w17, w17, w17              /* (diameter - 1)^2 */
    fmov d1, #0.5
    add w14, w2, #1
    scvtf d2, w14
    scvtf d3, w11
    fmul d3, d3, d1
    orr w3, w3, #0xff000000
    orr x3, x3, x3, lsl #24
    and x3, x3, #0x00ff00ff00ff00ff
.Lrow:
    sub w12, w5, w8
    sub w12, w12, #1
    cmp w12, w8
    csel w12, w12, w8, lt
    sub w12, w2, w12, lsl #1
    subs w12, w12, #1
    csel w12, w12, wzr, gt
    mul w12, w12, w12
    mov w10, w6
.Lpixel:
    mov w13, w11
    cbz w12, .Lpaint
    sub w14, w4, w10
    sub w14, w14, #1
    cmp w14, w10
    csel w14, w14, w10, lt
    sub w14, w2, w14, lsl #1
    subs w14, w14, #1
    b.le .Lpaint
    madd w14, w14, w14, w12
    subs w15, w14, w17
    b.le .Lpaint
    cmp w15, w2, lsl #2            /* outside (diameter + 1)^2 */
    b.ge .Lnext
    scvtf d0, w14
    fsqrt d0, d0
    fsub d0, d2, d0
    fmul d0, d0, d3
    fadd d0, d0, d1
    fcvtzs w13, d0
    cbz w13, .Lnext
.Lpaint:
    mov x14, x3
    cmp w13, #255
    b.eq .Lpack
    /* Four unsigned 16-bit lanes in one scalar register. A weighted
     * channel plus bias never exceeds 65153, so no carry crosses a lane. */
    ldr w14, [x0, x10, lsl #2]
    orr x14, x14, x14, lsl #24
    and x14, x14, #0x00ff00ff00ff00ff
    mov w15, #255
    sub w15, w15, w13
    mov x16, #0x0080008000800080
    madd x14, x14, x15, x16
    madd x14, x3, x13, x14
    lsr x15, x14, #8
    and x15, x15, #0x00ff00ff00ff00ff
    add x14, x14, x15
    lsr x14, x14, #8
    and x14, x14, #0x00ff00ff00ff00ff
.Lpack:
    orr x14, x14, x14, lsr #24
    str w14, [x0, x10, lsl #2]
.Lnext:
    add w10, w10, #1
    cmp w10, w7
    b.lt .Lpixel
    add x0, x0, x1
    add w8, w8, #1
    cmp w8, w9
    b.lt .Lrow
.Ldone:
    ret
endfunc aui_round
