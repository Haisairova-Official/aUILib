#include "../abi.inc"
function aui_semantic_snapshot
    cbz x0, .Lbad
    cbz x1, .Lbad
    ldr w2, [x0]
    cmp w2, 0
    b.le .Lbad
    ldp w2, w3, [x0, 8]
    sub w2, w2, 1
    cmp w2, 7
    b.hi .Lbad
    ldp x4, x5, [x0]
    stp x4, x5, [x1]
    ldp x4, x5, [x0, 16]
    stp x4, x5, [x1, 16]
    ldr x4, [x0, 32]
    str x4, [x1, 32]
    tbnz w3, 0, .Lprivate
    ldr x4, [x0, 40]
    str x4, [x1, 40]
    ldp x4, x5, [x0, 48]
    stp x4, x5, [x1, 48]
    b .Lok
.Lprivate:
    str xzr, [x1, 40]
    ldr w4, [x0, 48]
    mov w5, -1
    stp w4, w5, [x1, 48]
    stp w5, wzr, [x1, 56]
.Lok:
    mov w0, 1
    ret
.Lbad:
    mov w0, 0
    ret
endfunc aui_semantic_snapshot
