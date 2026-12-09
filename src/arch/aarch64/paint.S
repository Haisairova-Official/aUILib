#include "abi.inc"
#if !defined(AUI_SELECT) || defined(AUI_USE_LEGACY)
function aui_paint
    mov w4, 96
    aui_tail aui_paint_dpi
endfunc aui_paint
#endif

/* Stack: scratch rectangle, two crossfade pixels, two radii, saved registers.
 * x19 surface, x20 control, x21 palette, w22 flags, w23 body colour,
 * w24 kind or position, w25 radius, w26 grow, w27 ring, w28 inset. */
.macro metric dst, dip
    mov w9, \dip
    madd w9, w9, w4, w10
    udiv \dst, w9, w11
.endm
.macro fill radius, colour
    mov w2, \radius
    .ifc \colour,body
        mov w3, w23
    .else
        ldr w3, [x21, \colour]
    .endif
    bl .Ldraw
.endm

function aui_paint_dpi
    cbz x1, .Lreturn
    cbz x2, .Lreturn
    sub sp, sp, 128
    stp x19, x20, [sp, 32]
    stp x21, x22, [sp, 48]
    stp x23, x24, [sp, 64]
    stp x25, x26, [sp, 80]
    stp x27, x28, [sp, 96]
    str x30, [sp, 112]
    mov x19, x0
    mov x20, x1
    mov x21, x2
    mov w22, w3
    mov w10, 48
    mov w11, 768
    cmp w4, w10
    csel w4, w10, w4, lt
    cmp w4, w11
    csel w4, w11, w4, gt
    mov w11, 96
    metric w27, 2
    metric w25, 8
#if !defined(AUI_SELECT) || defined(AUI_USE_SWITCH) || defined(AUI_USE_SLIDER)
    metric w26, 1
    metric w28, 4
#endif
    and w9, w22, 1
    tst w22, 2
    mov w10, 2
    csel w9, w10, w9, ne
    ldr w23, [x21, w9, uxtw 2]
    ldr w24, [x20, 16]
    bl .Lcopy
#if !defined(AUI_SELECT) || defined(AUI_USE_CHECKBOX)
    cmp w24, 4
    b.eq .Lchoice
#endif
#if !defined(AUI_SELECT) || defined(AUI_USE_RADIO)
    cmp w24, 5
    b.eq .Lchoice
#endif
#if !defined(AUI_SELECT) || defined(AUI_USE_SLIDER)
    cmp w24, 3
    b.eq .Lslider
#endif
    cmp w24, 1
#if !defined(AUI_SELECT) || defined(AUI_USE_SWITCH)
    b.eq 1f
    cmp w24, 2
    b.ne .Ldone
    mov w25, 16384
1:
#else
    b.ne .Ldone
#endif
    tbz w22, 2, .Lbody
    neg w0, w27
    bl .Linset
    add w2, w25, w27
    cmp w24, 1
    csel w2, w2, w25, eq
    ldr w3, [x21, 20]
    bl .Ldraw
    bl .Lcopy
.Lbody:
#if !defined(AUI_SELECT) || defined(AUI_USE_SWITCH)
    cmp w24, 2
    b.eq .Lswitch
#endif
    fill w25, body
    b .Ldone

#if !defined(AUI_SELECT) || defined(AUI_USE_SWITCH)
.Lswitch:
    ldr w24, [x20, 20]
    mov w9, 1000
    tbnz w22, 3, 1f
    cmp w24, 0
    csel w24, w9, wzr, ne
1:  cmp w24, 0
    csel w24, wzr, w24, lt
    cmp w24, w9
    csel w24, w9, w24, gt
    ldr w10, [x21, 12]
    stp w10, w23, [sp, 16]
    add x0, sp, 16
    add x1, sp, 20
    mov w2, 1
    mov w3, 500
    add w3, w3, w24, lsl 8
    udiv w3, w3, w9
    aui_call aui_crossfade
    mov w2, 16384
    ldr w3, [sp, 16]
    bl .Ldraw
    mov w0, w28
    bl .Linset
    ldp w9, w10, [sp, 8]
    sub w9, w9, w10
    mov w11, 500
    madd w9, w9, w24, w11
    mov w11, 1000
    sdiv w9, w9, w11
    ldr w11, [sp]
    add w11, w11, w9
    str w11, [sp]
    str w10, [sp, 8]
    bl .Lgrow
    fill 16384, 16
    b .Ldone
#endif
#if !defined(AUI_SELECT) || defined(AUI_USE_SLIDER)
.Lslider:
    mov w10, 48
    mov w11, 96
    metric w25, 9
    ldr w9, [x20, 8]
    subs w9, w9, w25, lsl 1
    b.le .Ldone
    ldr w24, [x20, 20]
    cmp w24, 0
    csel w24, wzr, w24, lt
    mov w10, 100
    cmp w24, w10
    csel w24, w10, w24, gt
    mov w11, 50
    madd w24, w24, w9, w11
    udiv w24, w24, w10
    ldp w10, w11, [x20]
    add w10, w10, w25
    ldr w12, [x20, 12]
    add w11, w11, w12, asr 1
    str w11, [sp, 24]
    sub w11, w11, w28, lsr 1
    stp w10, w11, [sp]
    stp w9, w28, [sp, 8]
    fill 16384, 12
    str w24, [sp, 8]
    fill 16384, body
    ldr w9, [x20]
    add w9, w9, w24
    ldr w10, [sp, 24]
    sub w10, w10, w25
    lsl w11, w25, 1
    stp w9, w10, [sp]
    stp w11, w11, [sp, 8]
    tbz w22, 2, 1f
    neg w0, w27
    bl .Linset
    fill 16384, 20
    mov w0, w27
    bl .Linset
1:  fill 16384, 16
    mov w0, w28
    bl .Linset
    bl .Lgrow
    fill 16384, body
    b .Ldone
#endif

#if !defined(AUI_SELECT) || defined(AUI_USE_CHECKBOX) || defined(AUI_USE_RADIO)
.Lchoice:
    ldp w9, w10, [x20, 8]
    cmp w9, w10
    csel w26, w9, w10, lt
    cmp w26, 5
    b.lt .Ldone
    lsr w25, w26, 2
    cmp w24, 5
    mov w9, 16384
    csel w25, w9, w25, eq
    tbz w22, 2, 1f
    neg w0, w27
    bl .Linset
    fill w25, 20
    bl .Lcopy
1:  fill w25, body
    ldr w9, [x20, 20]
    cbnz w9, .Lchecked
    mov w0, w27
    bl .Linset
    fill w25, 12
    b .Ldone
.Lchecked:
#if !defined(AUI_SELECT) || defined(AUI_USE_RADIO)
    cmp w24, 5
    b.ne 2f
    lsr w0, w26, 2
    bl .Linset
    fill w25, 16
    b .Ldone
2:
#endif
#if !defined(AUI_SELECT) || defined(AUI_USE_CHECKBOX)
    lsr w9, w26, 3
    orr w9, w9, 1
    stp w9, w9, [sp, 8]
    ldp w10, w11, [sp]
    add w10, w10, w26, lsr 2
    lsr w26, w26, 1
    add w11, w11, w26
    sub w10, w10, w9, lsr 1
    sub w11, w11, w9, lsr 1
    stp w10, w11, [sp]
    lsr w24, w26, 2
    mov w23, 0
3:  fill w25, 16
    ldp w9, w10, [sp]
    add w9, w9, 1
    cmp w23, w24
    mov w11, 1
    csneg w11, w11, w11, lo
    add w10, w10, w11
    stp w9, w10, [sp]
    add w23, w23, 1
    cmp w23, w26
    b.le 3b
#endif
#endif
.Ldone:
    ldp x19, x20, [sp, 32]
    ldp x21, x22, [sp, 48]
    ldp x23, x24, [sp, 64]
    ldp x25, x26, [sp, 80]
    ldp x27, x28, [sp, 96]
    ldr x30, [sp, 112]
    add sp, sp, 128
.Lreturn:
    ret
.Ldraw:
    mov x0, x19
    mov x1, sp
    aui_tail aui_round
.Lcopy:
    ldp x9, x10, [x20]
    stp x9, x10, [sp]
    ret
#if !defined(AUI_SELECT) || defined(AUI_USE_SLIDER) || defined(AUI_USE_SWITCH)
.Lgrow:
    tst w22, 3
    b.eq .Lreturn
    neg w0, w26
#endif
.Linset:
    ldp w9, w10, [sp]
    ldp w11, w12, [sp, 8]
    add w9, w9, w0
    add w10, w10, w0
    sub w11, w11, w0, lsl 1
    sub w12, w12, w0, lsl 1
    stp w9, w10, [sp]
    stp w11, w12, [sp, 8]
    ret
endfunc aui_paint_dpi
