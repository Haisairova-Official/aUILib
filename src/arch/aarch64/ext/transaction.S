#include "../abi.inc"

#if !defined(AUI_SELECT) || defined(AUI_USE_TEXTINDEX)
/* Counter slots on the stack follow AUI_INDEX_* order. Every map and
 * scalar boundary is checked even after a possible match is found. */
function aui_text_index
    sub sp, sp, 16
    cbz x0, .Linvalid
    tbnz w1, 31, .Linvalid
    orr w4, w2, w3
    cmp w4, 3
    b.hi .Linvalid
    ldr x4, [x0]
    cbz x4, .Linvalid
    ldr w5, [x0, 20]
    tbnz w5, 31, .Linvalid
    mov x6, 0
    mov w7, 0
    cmp w2, 3
    b.eq .Lmap
    cmp w3, 3
    b.ne .Lstart
.Lmap:
    ldr x6, [x0, 8]
    cbz x6, .Linvalid
    ldr w7, [x0, 16]
    cmp w7, 0
    b.le .Linvalid
    ldr w8, [x6]
    cbnz w8, .Linvalid
.Lstart:
    mov w8, 0                   /* byte */
    mov w9, 0                   /* UTF-16 */
    mov w10, 0                  /* scalar */
    mov w11, 0                  /* next map index */
    mov w0, -1
.Lpoint:
    mov w12, -1
    cbz x6, .Lmatch
    cmp w11, w7
    b.hs .Linvalid
    ldr w13, [x6, x11, lsl 2]
    cmp w13, w8
    b.lt .Linvalid
    b.ne .Lmatch
    mov w12, w11
    add w11, w11, 1
.Lmatch:
    stp w8, w9, [sp]
    stp w10, w12, [sp, 8]
    ldr w13, [sp, w2, uxtw 2]
    cmp w13, w1
    b.ne 1f
    ldr w0, [sp, w3, uxtw 2]
1:  cmp w8, w5
    b.eq .Lend
    ldrb w12, [x4, x8]
    cbz w12, .Linvalid
    add w8, w8, 1
    add w9, w9, 1
    add w10, w10, 1
    cmp w12, 128
    b.lo .Lpoint
    cmp w12, 194
    b.lo .Linvalid
    cmp w12, 244
    b.hi .Linvalid
    cmp w8, w5
    b.hs .Linvalid
    ldrb w13, [x4, x8]
    mov w14, 1
    cmp w12, 224
    b.lo .Lcont
    mov w14, 2
    b.ne 1f
    cmp w13, 160
    b.lo .Linvalid
1:  cmp w12, 237
    b.ne 2f
    cmp w13, 160
    b.hs .Linvalid
2:  cmp w12, 240
    b.lo .Lcont
    mov w14, 3
    add w9, w9, 1
    b.ne 3f
    cmp w13, 144
    b.lo .Linvalid
3:  cmp w12, 244
    b.ne .Lcont
    cmp w13, 144
    b.hs .Linvalid
.Lcont:
    cmp w8, w5
    b.hs .Linvalid
    ldrb w13, [x4, x8]
    and w13, w13, 192
    cmp w13, 128
    b.ne .Linvalid
    add w8, w8, 1
    subs w14, w14, 1
    b.ne .Lcont
    b .Lpoint
.Lend:
    cmp w11, w7
    b.eq .Lreturn
.Linvalid:
    mov w0, -1
.Lreturn:
    add sp, sp, 16
    ret
endfunc aui_text_index
#endif

#if !defined(AUI_SELECT) || defined(AUI_USE_TRANSACTION)
/* x19=editor, x20=composition, x21=change, x22=preedit, w23=byte length.
 * Keep the temporary AuiTextMap local so no event pointer escapes. */
function aui_transaction
    sub sp, sp, 80
    stp x19, x20, [sp, 32]
    stp x21, x22, [sp, 48]
    stp x23, x30, [sp, 64]
    cbz x0, .Lreject
    cbz x1, .Lreject
    cbz x2, .Lreject
    mov x19, x0
    mov x20, x1
    mov x21, x2
    ldr w3, [x20, 16]
    cmp w3, 0
    b.le .Lreject
    ldr w4, [x21, 16]
    cmp w3, w4
    b.ne .Lstale
    ldr x3, [x20, 8]
    ldr x4, [x21, 8]
    cmp x3, x4
    b.ne .Lstale
    cmn x3, 1
    b.eq .Lreject
    ldr x22, [x20]
    cbz x22, .Lreject
    ldp w3, w4, [x20, 20]
    cmp w3, 0
    b.le .Lreject
    cmp w4, w3
    b.hs .Lreject
    ldrb w5, [x22, x4]
    cbnz w5, .Lreject
    ldr x0, [x19]
    cbz x0, .Lreject
    ldp w6, w23, [x19, 8]
    cmp w6, 0
    b.le .Lreject
    cmp w23, w6
    b.hs .Lreject
    ldrb w5, [x0, x23]
    cbnz w5, .Lreject
    subs x5, x22, x0
    b.lo 1f
    cmp x5, x6
    b.lo .Lreject
    b 2f
1:  neg x5, x5
    cmp x5, x3
    b.lo .Lreject
2:  ldr w5, [x21, 20]
    cmp w5, 4
    b.eq .Lclear
    cmp w5, 3
    b.eq .Lcheck
    cmp w5, 1
    b.eq .Lpreedit
    cmp w5, 2
    b.eq .Lcommit
    cmp w5, 5
    b.ne .Lreject
    cbnz w4, .Lstale
    ldr x5, [x21, 24]
    cbnz x5, .Lreject
.Lcommit:
    mov x0, x19
    ldp w1, w2, [x21, 24]
    ldr x3, [x21]
    aui_call aui_edit_apply_ime
    cbz w0, .Lreject
    b .Lclear
.Lpreedit:
    ldr x0, [x21]
    cbz x0, .Lreject
    mov w23, 0
1:  cmp w23, w3
    b.hs .Lreject
    ldrb w4, [x0, x23]
    cbz w4, .Lcheck
    add w23, w23, 1
    b 1b
.Lcheck:
    stp x0, xzr, [sp]
    stp wzr, w23, [sp, 16]
    mov x0, sp
    mov w1, 0
    mov w2, 0
    mov w3, 0
    aui_call aui_text_index
    cbnz w0, .Lreject
    ldr x0, [sp]
    ldp w1, w2, [x21, 32]
    ldr w3, [x21, 20]
    cmp w3, 1
    b.ne .Lbounds
    and w4, w1, w2
    cmn w4, 1
    b.eq .Lcopy
.Lbounds:
    cmp w1, w23
    b.hi .Lreject
    cmp w2, w23
    b.hi .Lreject
    ldrb w4, [x0, x1]
    and w4, w4, 192
    cmp w4, 128
    b.eq .Lreject
    ldrb w4, [x0, x2]
    and w4, w4, 192
    cmp w4, 128
    b.eq .Lreject
    cmp w3, 1
    b.eq .Lcopy
    stp w1, w2, [x19, 16]
    b .Lclear
.Lcopy:
    cmp x22, x0
    b.ls .Lforward
    mov w3, w23
1:  ldrb w4, [x0, x3]
    strb w4, [x22, x3]
    subs w3, w3, 1
    b.hs 1b
    b .Lcopied
.Lforward:
    mov w3, 0
1:  ldrb w4, [x0, x3]
    strb w4, [x22, x3]
    add w3, w3, 1
    cmp w3, w23
    b.ls 1b
.Lcopied:
    str w23, [x20, 24]
    stp w1, w2, [x20, 28]
    b .Lsuccess
.Lclear:
    strb wzr, [x22]
    stp wzr, wzr, [x20, 24]
    str wzr, [x20, 32]
.Lsuccess:
    ldr x3, [x20, 8]
    add x3, x3, 1
    str x3, [x20, 8]
    mov w0, 1
    b .Ldone
.Lstale:
    mov w0, -1
    b .Ldone
.Lreject:
    mov w0, 0
.Ldone:
    ldp x19, x20, [sp, 32]
    ldp x21, x22, [sp, 48]
    ldp x23, x30, [sp, 64]
    add sp, sp, 80
    ret
endfunc aui_transaction
#endif
