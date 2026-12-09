#include "abi.inc"
/* AuiEdit contains the caller's buffer and five signed 32-bit fields.
 * A valid cursor or selection endpoint is always a UTF-8 boundary. */
.equ CAP, 8
.equ LEN, 12
.equ CUR, 16
.equ ANC, 20
.equ OFF, 24

function aui_edit_init
    cbz x0, 1f
    cbz x1, 1f
    cmp w2, 0
    b.le 1f
    str x1, [x0]
    stp w2, wzr, [x0, CAP]
    stp wzr, wzr, [x0, CUR]
    str wzr, [x0, OFF]
    strb wzr, [x1]
    mov w0, 1
    ret
1:  mov w0, 0
    ret
endfunc aui_edit_init

#if !defined(AUI_SELECT) || defined(AUI_USE_MULTILINE)
function aui_edit_insert_lines
    mov w12, 1
    b .Linsert
endfunc aui_edit_insert_lines
#endif
function aui_edit_insert
#if !defined(AUI_SELECT) || defined(AUI_USE_MULTILINE)
    mov w12, 0
.Linsert:
#endif
    cbz x1, .Lbad
    ldp w6, w7, [x0, CUR]
    cmp w6, w7
    csel w2, w6, w7, lo
    csel w3, w6, w7, hi
    ldp w4, w5, [x0, CAP]
    sub w5, w5, w3              /* retained suffix, without NUL */
    sub w4, w4, w5
    sub w4, w4, w2              /* available bytes including NUL */
    mov w6, 0
/* Reject controls, overlong forms, surrogates and values above U+10FFFF
 * before touching any bytes in the destination. */
.Lscan:
    cmp w6, w4
    b.hs .Lbad
    ldrb w7, [x1, x6]
    cbz w7, .Lreplace
    add w6, w6, 1
#if !defined(AUI_SELECT) || defined(AUI_USE_MULTILINE)
    cbz w12, 1f
    sub w8, w7, 9
    cmp w8, 1
    b.ls .Lscan
1:
#endif
    cmp w7, 32
    b.lo .Lbad
    cmp w7, 127
    b.lo .Lscan
    cmp w7, 194
    b.lo .Lbad
    cmp w7, 244
    b.hi .Lbad
    ldrb w8, [x1, x6]
    mov w9, 1
    cmp w7, 194
    b.eq .Lmin160
    cmp w7, 224
    b.lo .Lcont
    mov w9, 2
    b.eq .Lmin160
    cmp w7, 237
    b.ne 1f
    cmp w8, 160
    b.hs .Lbad
1:  cmp w7, 240
    b.lo .Lcont
    mov w9, 3
    b.ne 2f
    cmp w8, 144
    b.lo .Lbad
2:  cmp w7, 244
    b.ne .Lcont
    cmp w8, 144
    b.hs .Lbad
    b .Lcont
.Lmin160:
    cmp w8, 160
    b.lo .Lbad
.Lcont:
    ldrb w8, [x1, x6]
    and w8, w8, 192
    cmp w8, 128
    b.ne .Lbad
    add w6, w6, 1
    subs w9, w9, 1
    b.ne .Lcont
    b .Lscan
.Lbad:
    mov w0, 0
    ret
.Lreplace:
    ldr x7, [x0]
    add w8, w2, w6
    stp w8, w8, [x0, CUR]
    add w9, w8, w5
    str w9, [x0, LEN]
    add x10, x7, x3
    add x11, x7, x8
    cmp w8, w3
    b.eq .Lcopy
    b.lo .Lforward
    /* Growing in place: copy the suffix backwards, starting with NUL. */
1:  ldrb w9, [x10, x5]
    strb w9, [x11, x5]
    subs w5, w5, 1
    b.hs 1b
    b .Lcopy
.Lforward:
    ldrb w9, [x10], 1
    strb w9, [x11], 1
    subs w5, w5, 1
    b.hs .Lforward
.Lcopy:
    cbz w6, 2f
    add x7, x7, x2
1:  ldrb w9, [x1], 1
    strb w9, [x7], 1
    subs w6, w6, 1
    b.ne 1b
2:  mov w0, 1
    ret
endfunc aui_edit_insert

function aui_edit_move
    ldr w3, [x0, LEN]
    cmp w1, 0
    csel w1, w1, wzr, gt
    cmp w1, w3
    csel w1, w1, w3, lo
    ldr x4, [x0]
1:  cbz w1, 2f
    ldrb w5, [x4, x1]
    and w5, w5, 192
    cmp w5, 128
    b.ne 2f
    sub w1, w1, 1
    b 1b
2:  str w1, [x0, CUR]
    cbnz w2, 3f
    str w1, [x0, ANC]
3:  ret
endfunc aui_edit_move

function aui_edit_key
    sub w3, w1, 1
    cmp w3, 6
    b.hi .Lkeyret
    ldp w4, w5, [x0, CUR]
    ldr w6, [x0, LEN]
    cmp w1, 7
    b.ne 1f
    stp w6, wzr, [x0, CUR]
    ret
1:  cmp w1, 3
    b.eq .Lhome
    cmp w1, 4
    b.eq .Lend
    cmp w4, w5
    b.eq .Lstep
    cmp w1, 5
    b.hs .Lerase
    cbnz w2, .Lstep
    cmp w4, w5
    csel w6, w4, w5, hi
    csel w4, w4, w5, lo
    cmp w1, 1
    csel w4, w4, w6, eq
    b .Lmove
.Lstep:
    ldr x7, [x0]
    tbz w1, 0, .Lright
1:  cbz w4, .Lmove
    sub w4, w4, 1
    ldrb w3, [x7, x4]
    and w3, w3, 192
    cmp w3, 128
    b.eq 1b
    b .Lmove
.Lright:
    cmp w4, w6
    b.hs .Lmove
    add w4, w4, 1
    ldrb w3, [x7, x4]
    and w3, w3, 192
    cmp w3, 128
    b.eq .Lright
    b .Lmove
.Lhome:
    mov w6, 0
.Lend:
    mov w4, w6
.Lmove:
    str w4, [x0, CUR]
    cmp w1, 5
    b.hs .Lerase
    cbnz w2, .Lkeyret
    str w4, [x0, ANC]
.Lkeyret:
    ret
.Lerase:
    adr x1, .Lempty
    aui_tail aui_edit_insert
.Lempty:
    .byte 0
endfunc aui_edit_key

function aui_edit_reveal
    tbnz w1, 31, 2f
    cmp w2, 0
    b.le 2f
    ldr w3, [x0, OFF]
    cmp w1, w3
    b.lt 1f
    sub w1, w1, w2
    add w1, w1, 1
    cmp w1, w3
    b.lt 2f
1:  str w1, [x0, OFF]
2:  ret
endfunc aui_edit_reveal

#if !defined(AUI_SELECT) || defined(AUI_USE_EDITPAINT)
/* The ninth argument is the theme pointer on the incoming stack.
 * [sp,0..15] holds the transient rectangle on each raster call. */
function aui_edit_paint
    sub sp, sp, 96
    stp x19, x20, [sp, 16]
    stp x21, x22, [sp, 32]
    stp x23, x24, [sp, 48]
    stp x25, x26, [sp, 64]
    stp x27, x30, [sp, 80]
    mov x19, x0
    mov x20, x1
    mov x21, x2
    ldr x22, [sp, 96]
    mov w23, w4
    mov w24, w5
    mov w25, w6
    mov w26, w7
    ldr w27, [x3, OFF]
    mov w2, 6
    ldr w3, [x22, 12]
    cbz w25, 1f
    ldr w3, [x22, 20]
1:  aui_call aui_round
    ldp w4, w5, [x20]
    ldp w6, w7, [x20, 8]
    add w4, w4, 1
    add w5, w5, 1
    subs w6, w6, 2
    b.le .Lpaintdone
    subs w7, w7, 2
    b.le .Lpaintdone
    stp w4, w5, [sp]
    stp w6, w7, [sp, 8]
    mov x0, x19
    mov x1, sp
    mov w2, 5
    ldr w3, [x22]
    aui_call aui_round
    cbz w25, .Lpaintdone
    ldp w4, w5, [x21]
    ldp w6, w7, [x21, 8]
    cmp w6, 0
    b.le .Lpaintdone
    stp w4, w5, [sp]
    stp w6, w7, [sp, 8]
    subs w23, w23, w27
    csel w23, w23, wzr, pl
    subs w24, w24, w27
    csel w24, w24, wzr, pl
    cmp w23, w6
    csel w23, w23, w6, le
    cmp w24, w6
    csel w24, w24, w6, le
    cmp w23, w24
    b.eq .Lcaret
    csel w5, w23, w24, lo
    add w4, w4, w5
    subs w6, w24, w23
    cneg w6, w6, mi
    str w4, [sp]
    str w6, [sp, 8]
    mov x0, x19
    mov x1, sp
    mov w2, 0
    ldr w3, [x22, 4]
    aui_call aui_round
.Lcaret:
    cbz w26, .Lpaintdone
    ldr w4, [x21, 8]
    cmp w23, w4
    b.ge .Lpaintdone
    ldr w5, [x21]
    add w4, w5, w23
    str w4, [sp]
    mov w4, 1
    str w4, [sp, 8]
    mov x0, x19
    mov x1, sp
    mov w2, 0
    ldr w3, [x22, 16]
    aui_call aui_round
.Lpaintdone:
    ldp x19, x20, [sp, 16]
    ldp x21, x22, [sp, 32]
    ldp x23, x24, [sp, 48]
    ldp x25, x26, [sp, 64]
    ldp x27, x30, [sp, 80]
    add sp, sp, 96
    ret
endfunc aui_edit_paint
#endif
