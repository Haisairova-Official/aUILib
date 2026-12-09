#include "../abi.inc"

#if !defined(AUI_SELECT) || defined(AUI_USE_ACTIONS)
function aui_action_match
    cbz x0, .Lnomatch
    str wzr, [x0, #20]
    ldr w3, [x0, #8]
    cmp w3, #2
    b.ne 1f
    str wzr, [x0, #16]
    ldr w4, [x0]
    cmp w4, #1
    b.ne .Lnomatch
    b 2f
1:  cmp w3, #1
    b.ne .Lnomatch
2:  ldp w4, w5, [x0]
    sub w6, w4, #1
    cmp w6, #2
    b.hi .Lnomatch
    cbz x1, .Lnomatch
    cmp w2, #0
    b.le .Lnomatch
    ldr w6, [x0, #12]
.Lmatch:
    ldp w7, w8, [x1]
    cmp w7, w4
    ccmp w8, w5, #0, eq
    b.ne .Lnext
    ldr w7, [x1, #8]
    cmp w7, w6
    b.ne .Lnext
    ldp w7, w8, [x1, #12]
    tbnz w8, #1, .Lnomatch
    cmp w3, #2
    b.ne 3f
    tbz w8, #0, .Lnomatch
3:  cmp w7, #0
    b.le .Lnomatch
    str w7, [x0, #20]
    mov w0, w7
    ret
.Lnext:
    add x1, x1, #20
    subs w2, w2, #1
    b.ne .Lmatch
.Lnomatch:
    mov w0, #0
    ret
endfunc aui_action_match
#endif

#if !defined(AUI_SELECT) || defined(AUI_USE_FOCUSROUTE)
function aui_focus_route
    cbz x0, .Lreturn
    stp x19, x20, [sp, #-96]!
    stp x21, x22, [sp, #16]
    stp x23, x24, [sp, #32]
    stp x25, x30, [sp, #48]
    mov x19, x0
    mov x20, x1
    mov w21, w2
    mov x22, x3
    cbz x1, .Lclear
    cmp w2, #0
    b.le .Lclear
    cbz x3, .Lclear
    ldr w23, [x22, #24]
    cmp w23, w21
    b.hi .Lclear
    ldr w24, [x22]
    cmp w24, #6
    b.eq .Lclear
    cmp w24, #5
    b.ne 1f
    str xzr, [x19]
    b .Lfocus
1:  ldr w0, [x19]
    bl .Lvalid
    str w0, [x19]
    ldr w0, [x19, #4]
    bl .Lvalid
    str w0, [x19, #4]
.Lfocus:
    ldr w0, [x19, #8]
    cmp w24, #4
    b.ne 2f
    ldr w0, [x22, #4]
2:  bl .Lvalid
    cbz w0, 3f
    add x1, x0, x0, lsl #2
    add x1, x20, x1, lsl #3
    ldur w1, [x1, #-20]
    tst w1, #4
    csel w0, w0, wzr, ne
3:  str w0, [x19, #8]
    cmp w24, #1
    b.ne .Ldone
    ldr w1, [x22, #8]
    cmp w1, #1
    b.ne .Ldone
    ldr w1, [x22, #20]
    cbnz w1, .Ldone
    ldr w1, [x22, #12]
    cmp w1, #1
    b.hi .Ldone
    ldr w2, [x22, #4]
    cmn w2, #9
    b.eq .Ltab
    cmp w2, #9
    b.ne .Ldone
    cmp w1, #0
    cneg w2, w2, ne
.Ltab:
    mov w1, #5
    str x1, [sp, #64]
    stp wzr, w2, [sp, #72]
    str xzr, [sp, #80]
    mov w25, #0
.Lstep:
    mov x0, x19
    mov x1, x20
    mov w2, w21
    add x3, sp, #64
    aui_call aui_dispatch
    ldr w0, [x19, #8]
    cmp w0, w25
    b.eq .Lempty
    cmp w25, #0
    csel w25, w0, w25, eq
    bl .Lvalid
    cbz w0, .Lstep
    b .Ldone
.Lclear:
    str xzr, [x19]
.Lempty:
    str wzr, [x19, #8]
    mov w0, #0
.Ldone:
    ldp x25, x30, [sp, #48]
    ldp x23, x24, [sp, #32]
    ldp x21, x22, [sp, #16]
    ldp x19, x20, [sp], #96
.Lreturn:
    ret

/* The scope marker clears only when the ancestry reaches its root. */
.Lvalid:
    sub w1, w0, #1
    cmp w1, w21
    b.hs .Linvalid
    mov w1, w0
    mov w2, w23
.Lancestor:
    cmp w1, w23
    csel w2, wzr, w2, eq
    add x3, x1, x1, lsl #2
    add x3, x20, x3, lsl #3
    ldp w3, w4, [x3, #-24]
    tst w4, #3
    b.ne .Linvalid
    cmp w3, w1
    b.hs .Linvalid
    mov w1, w3
    cbnz w1, .Lancestor
    cbz w2, .Lreturn
.Linvalid:
    mov w0, #0
    ret
endfunc aui_focus_route
#endif
