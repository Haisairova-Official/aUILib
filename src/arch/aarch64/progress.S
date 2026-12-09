#include "abi.inc"
function aui_progress
    stp x0, x1, [sp, -64]!
    stp x2, x3, [sp, 16]
    str x30, [sp, 32]
    ldr w2, [x1, 12]
    lsr w2, w2, 1
    ldr w3, [x3, 12]
    aui_call aui_round
    ldp x2, x3, [sp, 16]
    cmp w2, 0
    b.le 1f
    ldp x0, x1, [sp]
    ldp w4, w5, [x1, 8]
    ldr x6, [x1]
    mov w7, 1000
    cmp w2, w7
    csel w2, w2, w7, le
    mul w4, w4, w2
    add w4, w4, 999
    udiv w4, w4, w7
    str x6, [sp, 48]
    stp w4, w5, [sp, 56]
    add x1, sp, 48
    lsr w2, w5, 1
    ldr w3, [x3]
    aui_call aui_round
1:  ldr x30, [sp, 32]
    add sp, sp, 64
    ret
endfunc aui_progress
