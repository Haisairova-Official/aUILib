#include "abi.inc"
/* The temporary rectangle always holds the next clipped stroke. */
function aui_caption_icon
    ldp w4, w5, [x1, 8]
    cmp w4, w5
    csel w6, w4, w5, le
    cmp w6, 8
    b.lt .Lskip
    stp x19, x20, [sp, -80]!
    stp x21, x22, [sp, 16]
    stp x23, x24, [sp, 32]
    str x30, [sp, 48]
    mov x19, x0
    mov w20, w3
    lsr w23, w6, 5
    cmp w23, 0
    cinc w23, w23, eq
    add w6, w6, w6, lsl 2
    lsr w21, w6, 5
    ldp w7, w22, [x1]
    add w7, w7, w4, lsr 1
    add w22, w22, w5, lsr 1
    sub w7, w7, w21
    lsl w8, w21, 1
    stp w7, w22, [sp, 64]
    stp w8, w23, [sp, 72]
    cmp w2, 1
    b.eq .Lclose
    cmp w2, 2
    b.eq .Lmax
    cmp w2, 3
    b.ne .Ldone
    bl .Lstroke
    b .Ldone
.Lmax:
    sub w24, w22, w21
    str w24, [sp, 68]
    bl .Lstroke
    add w7, w22, w21
    sub w7, w7, w23
    str w7, [sp, 68]
    bl .Lstroke
    lsl w21, w21, 1
    str w24, [sp, 68]
    stp w23, w21, [sp, 72]
    bl .Lstroke
    ldr w7, [sp, 64]
    sub w21, w21, w23
    add w7, w7, w21
    str w7, [sp, 64]
    bl .Lstroke
    b .Ldone
.Lclose:
    str w23, [sp, 72]
    neg w24, w21
1:  add w7, w22, w24
    str w7, [sp, 68]
    bl .Lstroke
    sub w7, w22, w24
    str w7, [sp, 68]
    bl .Lstroke
    ldr w7, [sp, 64]
    add w7, w7, 1
    str w7, [sp, 64]
    add w24, w24, 1
    cmp w24, w21
    b.le 1b
.Ldone:
    ldr x30, [sp, 48]
    ldp x23, x24, [sp, 32]
    ldp x21, x22, [sp, 16]
    ldp x19, x20, [sp], 80
.Lskip:
    ret
.Lstroke:
    mov x0, x19
    add x1, sp, 64
    mov w2, 0
    mov w3, w20
    aui_tail aui_round
endfunc aui_caption_icon
