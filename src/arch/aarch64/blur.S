/* One horizontal and one vertical sliding box. The scalar 16-bit lanes
 * B,R,G,A each hold at most 129 * 255. Integer division rounds down. */
#include "abi.inc"
.macro expand addr
    ldr w15, [\addr]
    orr x15, x15, x15, lsl #24
    and x15, x15, #0x00ff00ff00ff00ff
.endm
function aui_blur
    cbz x0, .Ldone
    cbz x1, .Ldone
    cmp x0, x1
    b.eq .Ldone
    sub w2, w2, #1
    sub w3, w3, #1
    orr w5, w2, w3
    cmp w5, #16384
    b.hs .Ldone
    cmp w4, #0
    b.le .Ldone
    mov w5, #64
    cmp w4, w5
    csel w4, w4, w5, lt
    add w2, w2, #1
    add w3, w3, #1
    lsl x5, x2, #2
    mov x6, #4
    lsl w7, w4, #1
    add w7, w7, #1
    mov w17, #2
.Lpass:
    mov w8, w3
.Lline:
    sub w9, w2, #1
    madd x9, x9, x6, x0
    mov x10, x0
    msub x11, x4, x6, x0
    mov x12, x1
    expand x0
    madd x13, x15, x4, x15
    mov w14, w4
.Lseed:
    add x15, x10, x6
    cmp x10, x9
    csel x10, x15, x9, lo
    expand x10
    add x13, x13, x15
    subs w14, w14, #1
    b.ne .Lseed
    mov w14, w2
.Lpixel:
    uxth w16, w13
    udiv w16, w16, w7
    .irp bit,16,32
        ubfx x15, x13, #\bit, #16
        udiv w15, w15, w7
        orr w16, w16, w15, lsl #(\bit % 24)
    .endr
    lsr x15, x13, #48
    udiv w15, w15, w7
    orr w16, w16, w15, lsl #24
    str w16, [x12]
    subs w14, w14, #1
    b.eq .Lnext
    add x12, x12, x6
    cmp x11, x0
    csel x16, x11, x0, ge
    add x11, x11, x6
    expand x16
    sub x13, x13, x15
    add x15, x10, x6
    cmp x10, x9
    csel x10, x15, x9, lo
    expand x10
    add x13, x13, x15
    b .Lpixel
.Lnext:
    add x0, x0, x5
    add x1, x1, x5
    subs w8, w8, #1
    b.ne .Lline
    subs w17, w17, #1
    b.eq .Ldone
    mul x8, x5, x3
    sub x9, x1, x8
    sub x1, x0, x8
    mov x0, x9
    mov x8, x2
    mov x2, x3
    mov x3, x8
    mov x8, x5
    mov x5, x6
    mov x6, x8
    b .Lpass
.Ldone:
    ret
endfunc aui_blur
