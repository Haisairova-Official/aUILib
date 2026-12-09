#include "../abi.inc"

#if !defined(AUI_SELECT) || defined(AUI_USE_TOUCH)
/* 32-byte contact slots, indexed by stable ID, never by event order. */
function aui_touch
    cbz x3, .Linvalid
    cbz x0, .Linvalid
    cbz x2, .Linvalid
    sub w4, w1, 1
    cmp w4, 4095
    b.hi .Linvalid
    ldp w4, w5, [x2]
    sub w6, w4, 1
    cmp w6, 4
    b.hi .Linvalid
    ldp w6, w7, [x2, 8]
    ldp w8, w9, [x2, 16]
    cmp w4, 4
    b.hs .Lprepare
    mov w10, 0x40000000
    add w11, w6, w10
    add w12, w7, w10
    orr w11, w11, w12
    orr w11, w11, w9
    tbnz w11, 31, .Linvalid
.Lprepare:
    str w5, [x3, 4]
    stp w6, w7, [x3, 8]
    stp wzr, wzr, [x3, 16]
    stp w8, wzr, [x3, 24]
    cmp w4, 5
    b.eq .Lreset
    mov x10, xzr
.Lscan:
    ldr w11, [x0]
    cbnz w11, 1f
    mov x10, x0
    b 2f
1:  ldr w12, [x0, 4]
    cmp w12, w5
    b.eq .Lfound
2:  add x0, x0, 32
    subs w1, w1, 1
    b.ne .Lscan
    cmp w4, 1
    b.ne .Lnone
    cbz x10, .Linvalid
    stp w4, w5, [x10]
    stp w6, w7, [x10, 8]
    stp w6, w7, [x10, 16]
    stp w8, w8, [x10, 24]
    b .Lemit
.Lfound:
    cmp w4, 1
    b.eq .Lnone
    cmp w4, 4
    b.eq .Lrelease
    ldr w12, [x0, 28]
    sub w12, w8, w12
    tbnz w12, 31, .Lnone
    str w12, [x3, 28]
    cmp w11, 3
    b.eq .Lheld
    cmp w11, 2
    b.eq .Ldrag
    ldp w12, w13, [x0, 8]
    sub w12, w6, w12
    sub w13, w7, w13
    add w12, w12, w9
    add w13, w13, w9
    lsl w9, w9, 1
    cmp w12, w9
    ccmp w13, w9, 2, ls
    b.hi .Ldrag
    cmp w4, 3
    b.eq .Ltap
    mov w4, 0
    b .Lupdate
.Ldrag:
    ldp w12, w13, [x0, 16]
    sub w12, w6, w12
    sub w13, w7, w13
    stp w12, w13, [x3, 16]
    cmp w4, 3
    b.eq .Lenddrag
    mov w11, 2
    str w11, [x0]
    mov w4, 7
.Lupdate:
    stp w6, w7, [x0, 16]
    str w8, [x0, 28]
    b .Lemit
.Lheld:
    cmp w4, 3
    b.ne .Lnone
.Lenddrag:
    mov w4, 9
    b .Lrelease
.Ltap:
    mov w4, 8
.Lrelease:
    str wzr, [x0]
    b .Lemit
.Lreset:
    str wzr, [x0], 32
    subs w1, w1, 1
    b.ne .Lreset
    b .Lemit
.Linvalid:
    mov w4, -1
    cbz x3, .Lexit
    b .Lemit
.Lnone:
    mov w4, 0
.Lemit:
    str w4, [x3]
.Lexit:
    mov w0, w4
    ret
endfunc aui_touch
#endif

#if !defined(AUI_SELECT) || defined(AUI_USE_GESTURESCROLL)
function aui_gesture_scroll
    cbz x0, 2f
    cbz x1, 2f
    ldr w3, [x1]
    cmp w3, 7
    ccmp w3, 9, 4, ne
    b.ne 2f
    ldp w3, w4, [x1, 16]
    cmp w2, 0
    csel w1, w4, w3, eq
    neg w1, w1
    ldr w4, [x0, 8]
    stp x0, x30, [sp, -32]!
    str w4, [sp, 16]
    aui_call aui_scroll_by
    ldr w4, [sp, 16]
    ldp x0, x30, [sp], 32
    ldr w3, [x0, 8]
    cmp w3, w4
    cset w0, ne
    ret
2:  mov w0, 0
    ret
endfunc aui_gesture_scroll
#endif

#if !defined(AUI_SELECT) || defined(AUI_USE_LONGPRESS)
function aui_long_press
    cbz x0, 3f
    cbz x2, 3f
    sub w4, w1, 1
    cmp w4, 4095
    b.hi 3f
    tbnz w3, 31, 3f
    ldp w4, w5, [x2]
    cmp w4, 6
    b.ne 3f
1:  ldr w6, [x0]
    cmp w6, 1
    b.ne 2f
    ldr w7, [x0, 4]
    cmp w7, w5
    b.eq .Ltimer
2:  add x0, x0, 32
    subs w1, w1, 1
    b.ne 1b
3:  mov w0, 0
    ret
.Ltimer:
    ldr w4, [x2, 16]
    ldp w5, w6, [x0, 24]
    sub w6, w4, w6
    tbnz w6, 31, 3b
    sub w5, w4, w5
    cmp w5, w3
    b.lo 3b
    mov w5, 3
    str w4, [x0, 28]
    str w5, [x0]
    mov w0, 10
    ret
endfunc aui_long_press
#endif

#if !defined(AUI_SELECT) || defined(AUI_USE_INERTIA)
function aui_inertia
    cbz x0, .Lzero
    cbz x1, .Ltick
    ldp w4, w5, [x1]
    cmp w4, 5
    b.eq .Lstop
    cmp w4, 1
    b.eq .Lstart
    ldp w6, w7, [x0]
    cmp w5, w7
    b.ne .Lzero
    cmp w4, 4
    b.eq .Lstop
    cmp w6, 1
    b.ne .Lzero
    cmp w4, 8
    b.eq .Lstop
    cmp w4, 7
    ccmp w4, 9, 4, ne
    b.ne .Lzero
    ldr w6, [x1, 28]
    mov w7, 0
    cmp w6, 100
    b.hi .Lsave
    ldp w8, w9, [x1, 16]
    cmp w3, 0
    csel w8, w9, w8, eq
    cbnz w8, .Lspeed
    ldr w8, [x0, 8]
    cmp w4, 9
    csel w7, w8, wzr, eq
    b .Lsave
.Lspeed:
    cmp w6, 0
    cinc w6, w6, eq
    mov w7, -1000
    smull x7, w8, w7
    sdiv x7, x7, x6
    mov x8, -8192
    cmp x7, x8
    csel x7, x7, x8, ge
    mov x8, 8192
    cmp x7, x8
    csel x7, x7, x8, le
.Lsave:
    str w7, [x0, 8]
    cmp w4, 9
    b.ne .Lzero
    cbz w7, .Lstop
    mov w6, 2
    str w6, [x0]
    ldr w6, [x1, 24]
    str w6, [x0, 16]
    b .Lzero
.Lstart:
    stp w4, w5, [x0]
    stp wzr, wzr, [x0, 8]
    str wzr, [x0, 16]
    b .Lzero
.Ltick:
    ldr w4, [x0]
    cmp w4, 2
    b.ne .Lzero
    ldr w4, [x0, 16]
    sub w4, w2, w4
    cmp w4, 0
    b.le .Lzero
    cmp w4, 250
    b.hi .Lstop
    str w2, [x0, 16]
    ldp w5, w6, [x0, 8]
    cmp w5, 0
    cneg w7, w5, mi
    subs w8, w7, w4, lsl 2
    b.gt 1f
    add w4, w7, 3
    lsr w4, w4, 2
    mov w8, 0
    str wzr, [x0]
1:  cmp w5, 0
    cneg w8, w8, mi
    add w5, w5, w8
    madd w6, w5, w4, w6
    mov w7, 2000
    sdiv w9, w6, w7
    msub w6, w9, w7, w6
    stp w8, w6, [x0, 8]
    mov w0, w9
    ret
.Lstop:
    stp wzr, wzr, [x0]
    stp wzr, wzr, [x0, 8]
    str wzr, [x0, 16]
.Lzero:
    mov w0, 0
    ret
endfunc aui_inertia
#endif
