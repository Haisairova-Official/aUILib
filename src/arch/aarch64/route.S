#include "abi.inc"
/* x19=route, x20=one-before-first node, w21=count, x22=message,
 * w23=candidate ID, w24=event type or Tab direction. */
.macro node out, id
    add \out, \id, \id, lsl 2
    add \out, x20, \out, lsl 3
.endm

function aui_dispatch
    stp x19, x20, [sp, -64]!
    stp x21, x22, [sp, 16]
    stp x23, x24, [sp, 32]
    stp x25, x30, [sp, 48]
    mov x19, x0
    sub x20, x1, 40
    mov w21, w2
    mov x22, x3
    cmp w21, 0
    b.le .Lclear
    ldr w24, [x22]
    cmp w24, 7
    b.eq .Lclear
    cmp w24, 5
    b.hs .Lkeyboard
    mov w23, w21
.Lscan:
    mov w0, 1
    bl .Lvalid
    cbnz w0, .Lhit
    subs w23, w23, 1
    b.ne .Lscan
.Lhit:
    str w23, [x19]
    cmp w24, 2
    b.ne .Lcaptured
    str w23, [x19, 4]
    mov w1, w23
.Lnearest:
    cbz w1, .Lfocus
    node x2, x1
    ldr w3, [x2, 20]
    tbnz w3, 2, .Lfocus
    ldr w1, [x2, 16]
    b .Lnearest
.Lfocus:
    str w1, [x19, 8]
    b .Ldeliver
.Lcaptured:
    cmp w24, 4
    b.eq .Ldeliver
    ldr w1, [x19, 4]
    cbz w1, .Ldeliver
    mov w23, w1
    cmp w24, 3
    b.ne 1f
    str wzr, [x19, 4]
1:  mov w0, 0
    bl .Lvalid
    cbnz w0, .Ldeliver
    str wzr, [x19, 4]
    b .Lnone
.Lkeyboard:
    ldr w23, [x19, 8]
    cmp w24, 5
    b.ne .Lkeytarget
    ldr w1, [x22, 12]
    mov w24, 1
    cmp w1, 9
    b.eq .Ltab
    cmn w1, 9
    b.ne .Lkeytarget
    mov w24, -1
.Ltab:
    mov w25, w21
.Lseek:
    add w23, w23, w24
    cmp w23, 0
    csel w23, w21, w23, le
    cmp w23, w21
    b.ls 1f
    mov w23, 1
1:  mov w0, 0
    bl .Lvalid
    cbz w0, 2f
    node x1, x23
    ldr w1, [x1, 20]
    tbnz w1, 2, .Ltabfound
2:  subs w25, w25, 1
    b.ne .Lseek
    mov w23, 0
.Ltabfound:
    str w23, [x19, 8]
    b .Lnone
.Lkeytarget:
    mov w0, 0
    bl .Lvalid
    cbnz w0, .Ldeliver
    str wzr, [x19, 8]
    b .Lnone
.Ldeliver:
    cbz w23, .Lnone
    node x25, x23
    ldp x3, x0, [x25, 24]
    cbz x3, .Lparent
    mov w1, w23
    mov x2, x22
    blr x3
    cbnz w0, .Lconsumed
.Lparent:
    ldr w1, [x25, 16]
    cmp w1, w23
    b.hs .Lnone
    mov w23, w1
    b .Ldeliver
.Lclear:
    stp wzr, wzr, [x19]
    str wzr, [x19, 8]
.Lnone:
    mov w23, 0
.Lconsumed:
    mov w0, w23
    ldp x21, x22, [sp, 16]
    ldp x23, x24, [sp, 32]
    ldp x25, x30, [sp, 48]
    ldp x19, x20, [sp], 64
    ret

/* w0 selects pointer clipping. Reject malformed parent IDs at each step. */
.Lvalid:
    sub w1, w23, 1
    cmp w1, w21
    b.hs .Linvalid
    mov w1, w23
.Lancestor:
    node x2, x1
    ldr w3, [x2, 20]
    tst w3, 3
    b.ne .Linvalid
    cbz w0, .Lascend
    cmp w1, w23
    b.ne 1f
    tbnz w3, 3, .Linvalid
1:  ldp w3, w4, [x22, 4]
    ldp w5, w6, [x2]
    sub w3, w3, w5
    sub w4, w4, w6
    ldp w5, w6, [x2, 8]
    cmp w3, w5
    b.hs .Linvalid
    cmp w4, w6
    b.hs .Linvalid
.Lascend:
    ldr w3, [x2, 16]
    cmp w3, w1
    b.hs .Linvalid
    mov w1, w3
    cbnz w1, .Lancestor
    mov w0, 1
    ret
.Linvalid:
    mov w0, 0
    ret
endfunc aui_dispatch
