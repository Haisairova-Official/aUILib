#include "abi.inc"
/* Scratch has two lives: blur workspace, then a coverage mask. The
 * destination remains untouched until the final compositing pass. */
function aui_glass
    cbz x0, .Lfail
    cbz x1, .Lfail
    cbz x5, .Lfail
    cbz x6, .Lfail
    cmp x5, x6
    b.eq .Lfail
    ldr x7, [x0]
    cbz x7, .Lfail
    cmp x7, x5
    b.eq .Lfail
    cmp x7, x6
    b.eq .Lfail
    ldp w8, w9, [x0, #8]
    ldr w10, [x0, #16]
    cmp w10, w8
    b.lt .Lfail
    sub w8, w8, #1
    sub w9, w9, #1
    orr w11, w8, w9
    cmp w11, #16384
    b.hs .Lfail
    ldp w11, w12, [x1]
    cmp w11, w8
    b.hi .Lfail
    cmp w12, w9
    b.hi .Lfail
    sub w8, w8, w11
    sub w9, w9, w12
    ldp w13, w14, [x1, #8]
    sub w15, w13, #1
    cmp w15, w8
    b.hi .Lfail
    sub w15, w14, #1
    cmp w15, w9
    b.hi .Lfail

    stp x29, x30, [sp, #-144]!
    mov x29, sp
    stp x19, x20, [sp, #16]
    stp x21, x22, [sp, #32]
    stp x23, x24, [sp, #48]
    stp x25, x26, [sp, #64]
    str x27, [sp, #80]
    madd x11, x10, x12, x11
    add x19, x7, x11, lsl #2
    mov x20, x5
    mov x21, x6
    mov w22, w13
    mov w23, w14
    sub w24, w10, w22
    lsl x24, x24, #2
    mov w25, w2
    mov w26, w3
    mov w27, w4
    mov x7, x19
    mov w8, w23
.Lcopy:
    mov w9, w22
1:  ldr w10, [x7], #4
    str w10, [x5], #4
    subs w9, w9, #1
    b.ne 1b
    add x7, x7, x24
    subs w8, w8, #1
    b.ne .Lcopy
    .rept 2
        mov x0, x20
        mov x1, x21
        mov w2, w22
        mov w3, w23
        mov w4, w26
        aui_call aui_blur
    .endr
    str x20, [sp, #96]
    stp w22, w23, [sp, #104]
    str w22, [sp, #112]
    str xzr, [sp, #120]
    stp w22, w23, [sp, #128]
    add x0, sp, #96
    add x1, sp, #120
    mov w2, #0
    mov w3, w27
    aui_call aui_round
    mul w7, w22, w23
    mov x8, x21
    mov w9, #0xff000000
1:  str w9, [x8], #4
    subs w7, w7, #1
    b.ne 1b
    str x21, [sp, #96]
    add x0, sp, #96
    add x1, sp, #120
    mov w2, w25
    mov w3, #-1
    aui_call aui_round

    mov x7, #0x0080008000800080
.Lrow:
    mov w8, w22
.Lpixel:
    ldrb w9, [x21], #4
    ldr w10, [x20], #4
    cbz w9, .Lskip
    cmp w9, #255
    b.eq .Lwrite
    ldr w11, [x19]
    orr x10, x10, x10, lsl #24
    orr x11, x11, x11, lsl #24
    and x10, x10, #0x00ff00ff00ff00ff
    and x11, x11, #0x00ff00ff00ff00ff
    eor w12, w9, #255
    madd x10, x10, x9, x7
    madd x10, x11, x12, x10
    lsr x11, x10, #8
    and x11, x11, #0x00ff00ff00ff00ff
    add x10, x10, x11
    lsr x10, x10, #8
    and x10, x10, #0x00ff00ff00ff00ff
    orr x10, x10, x10, lsr #24
.Lwrite:
    str w10, [x19]
.Lskip:
    add x19, x19, #4
    subs w8, w8, #1
    b.ne .Lpixel
    add x19, x19, x24
    subs w23, w23, #1
    b.ne .Lrow
    mov w0, #1
    ldp x19, x20, [sp, #16]
    ldp x21, x22, [sp, #32]
    ldp x23, x24, [sp, #48]
    ldp x25, x26, [sp, #64]
    ldr x27, [sp, #80]
    ldp x29, x30, [sp], #144
    ret
.Lfail:
    mov w0, #0
    ret
endfunc aui_glass
