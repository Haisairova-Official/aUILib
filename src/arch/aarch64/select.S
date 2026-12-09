#include "abi.inc"
function aui_select
    cbz x1, .Lcancel
    cmn w2, 5
    b.eq .Lcancel
    cmn w2, 1
    b.eq .Lopen
    ldr w3, [x0, 4]
    cmn w2, 2
    ccmn w2, 3, 4, ne
    b.eq .Lnext
    cmn w2, 4
    csel w3, w3, w2, eq
    cmp w3, 63
    b.hi .Lsame
    lsr x4, x1, x3
    tbz x4, 0, .Lsame
    ldr w4, [x0]
    stp w3, w3, [x0]
    str wzr, [x0, 8]
    cmp w4, w3
    cset w0, ne
    ret
.Lopen:
    ldr w3, [x0]
    cmp w3, 63
    b.hi 1f
    lsr x4, x1, x3
    tbnz x4, 0, .Lhighlight
1:  mov w3, -1
.Lnext:
    stp x0, x30, [sp, -16]!
    mov x0, x1
    mov w1, w3
    cmn w2, 3
    cset w2, eq
    aui_call aui_focus_next
    mov w3, w0
    ldp x0, x30, [sp], 16
.Lhighlight:
    mov w4, 1
    stp w3, w4, [x0, 4]
    b .Lsame
.Lcancel:
    ldr w3, [x0]
    stp w3, wzr, [x0, 4]
.Lsame:
    mov w0, 0
    ret
endfunc aui_select
