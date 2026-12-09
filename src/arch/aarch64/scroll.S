#include "abi.inc"
function aui_scroll_range
    cmp w1, 0
    csel w1, w1, wzr, ge
    cmp w2, 0
    csel w2, w2, wzr, ge
    stp w1, w2, [x0]
    cmp w1, w2
    b.gt 1f
    str wzr, [x0, 12]
1:  mov w1, 0
    aui_tail aui_scroll_by
endfunc aui_scroll_range

function aui_scroll_by
    ldr w2, [x0, 8]
    ldrsw x3, [x0]
    ldr w4, [x0, 4]
    add x2, x2, w1, sxtw
    sub x3, x3, x4
    cmp x2, x3
    csel x2, x2, x3, le
    cmp x2, 0
    csel x2, x2, xzr, ge
    str w2, [x0, 8]
    ret
endfunc aui_scroll_by

function aui_scroll_thumb
    ldp w3, w4, [x1]
    ldp w5, w6, [x1, 8]
    ldp w7, w8, [x0]
    cmp w8, w7
    b.ge .Lhidden
    cmp w6, 0
    b.le .Lhidden
    umull x9, w8, w6
    udiv x9, x9, x7
    mov w10, 16
    cmp w9, w10
    csel w9, w9, w10, hs
    cmp w9, w6
    csel w9, w9, w6, ls
    sub w6, w6, w9
    ldr w10, [x0, 8]
    umull x6, w6, w10
    sub w7, w7, w8
    udiv x6, x6, x7
    add w4, w4, w6
    b .Lpublish
.Lhidden:
    mov w9, 0
.Lpublish:
    stp w3, w4, [x2]
    stp w5, w9, [x2, 8]
    ret
endfunc aui_scroll_thumb

function aui_scroll_pointer
    cbnz w4, .Ldown
    ldr w1, [x0, 12]
    str wzr, [x0, 12]
    mov w0, w1
    ret
.Ldown:
    stp x19, x20, [sp, -64]!
    stp x21, x22, [sp, 16]
    str x30, [sp, 32]
    mov x19, x0
    mov x20, x1
    mov w21, w2
    mov w22, w3
    add x2, sp, 48
    aui_call aui_scroll_thumb
    ldr w5, [sp, 60]
    cbz w5, .Lmiss
    ldr w6, [x19, 12]
    cbz w6, .Lpress
    cmp w6, 1
    b.ne .Lhandled
    ldr w7, [x20, 12]
    subs w7, w7, w5
    b.le .Lhandled
    /* Signed 64-bit drag distance, clamped to the usable track. */
    ldrsw x8, [x19, 16]
    ldrsw x9, [x20, 4]
    sxtw x10, w22
    sub x10, x10, x8
    subs x10, x10, x9
    csel x10, x10, xzr, ge
    cmp x10, x7
    csel x10, x10, x7, le
    ldp w8, w9, [x19]
    sub w8, w8, w9
    umull x10, w10, w8
    udiv x10, x10, x7
    str w10, [x19, 8]
    b .Lhandled
.Lpress:
    ldp w6, w7, [x20]
    ldp w8, w9, [x20, 8]
    sub w6, w21, w6
    sub w7, w22, w7
    cmp w6, w8
    ccmp w7, w9, 2, lo
    b.hs .Lmiss
    ldr w6, [sp, 52]
    sub w6, w22, w6
    cmp w6, w5
    b.hs .Lpage
    mov w7, 1
    stp w7, w6, [x19, 12]
    b .Lhandled
.Lpage:
    mov w7, 2
    str w7, [x19, 12]
    mov x0, x19
    ldr w1, [x19, 4]
    cmp w6, 0
    cneg w1, w1, mi
    aui_call aui_scroll_by
.Lhandled:
    mov w0, 1
    b .Ldone
.Lmiss:
    mov w0, 0
.Ldone:
    ldp x21, x22, [sp, 16]
    ldr x30, [sp, 32]
    ldp x19, x20, [sp], 64
    ret
endfunc aui_scroll_pointer

#if !defined(AUI_SELECT) || defined(AUI_USE_SCROLLPAINT)
function aui_scroll_paint
    stp x19, x20, [sp, -64]!
    stp x21, x22, [sp, 16]
    str x30, [sp, 32]
    mov x19, x0
    mov x20, x1
    mov x21, x2
    mov x22, x3
    mov x0, x1
    mov x1, x2
    add x2, sp, 48
    aui_call aui_scroll_thumb
    ldr w2, [sp, 60]
    cbz w2, 1f
    mov x0, x19
    mov x1, x21
    ldr w2, [x21, 8]
    lsr w2, w2, 1
    ldr w3, [x22, 12]
    aui_call aui_round
    mov x0, x19
    add x1, sp, 48
    ldr w2, [x21, 8]
    lsr w2, w2, 1
    ldr w4, [x20, 12]
    ldp w3, w5, [x22, 16]
    cmp w4, 0
    csel w3, w3, w5, eq
    aui_call aui_round
1:  ldp x21, x22, [sp, 16]
    ldr x30, [sp, 32]
    ldp x19, x20, [sp], 64
    ret
endfunc aui_scroll_paint
#endif
