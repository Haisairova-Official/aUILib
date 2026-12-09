#include "abi.inc"
/* Follow the tail only when the previous view was already at its end. */
function aui_viewport
    cmp w2, 0
    ccmp w3, 0, 4, gt
    b.le 1f
    stp x19, x20, [sp, -32]!
    str x30, [sp, 16]
    mov x19, x0
    ldp w20, w4, [x0]
    ldr w5, [x0, 8]
    sub w20, w20, w4
    sub w20, w20, w5
    udiv w2, w2, w3
    cmp w2, 0
    cinc w2, w2, eq
    aui_call aui_scroll_range
    cmp w20, 0
    b.gt 2f
    mov x0, x19
    mov w1, 0x7fffffff
    aui_call aui_scroll_by
2:  ldp w0, w1, [x19]
    ldr w2, [x19, 8]
    sub w0, w0, w2
    cmp w0, w1
    csel w0, w0, w1, le
    ldr x30, [sp, 16]
    ldp x19, x20, [sp], 32
    ret
1:  mov w0, 0
    ret
endfunc aui_viewport
