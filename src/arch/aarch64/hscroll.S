#include "abi.inc"
/* Swap axes in a temporary rectangle, including the thumb before painting. */
function aui_hscroll_pointer
    ldp w5, w6, [x1]
    ldp w7, w8, [x1, 8]
    sub sp, sp, 32
    str x30, [sp, 16]
    stp w6, w5, [sp]
    stp w8, w7, [sp, 8]
    mov x1, sp
    mov w5, w2
    mov w2, w3
    mov w3, w5
    aui_call aui_scroll_pointer
    ldr x30, [sp, 16]
    add sp, sp, 32
    ret
endfunc aui_hscroll_pointer

function aui_hscroll_paint
    stp x19, x20, [sp, -64]!
    stp x21, x22, [sp, 16]
    str x30, [sp, 32]
    mov x19, x0
    mov x20, x1
    mov x21, x2
    mov x22, x3
    ldp w5, w6, [x2]
    ldp w7, w8, [x2, 8]
    stp w6, w5, [sp, 48]
    stp w8, w7, [sp, 56]
    mov x0, x1
    add x1, sp, 48
    mov x2, x1
    aui_call aui_scroll_thumb
    ldp w7, w8, [sp, 56]
    cbz w8, 1f
    ldp w5, w6, [sp, 48]
    stp w6, w5, [sp, 48]
    stp w8, w7, [sp, 56]
    mov x0, x19
    mov x1, x21
    lsr w2, w7, 1
    ldr w3, [x22, 12]
    aui_call aui_round
    mov x0, x19
    add x1, sp, 48
    ldr w2, [x21, 12]
    lsr w2, w2, 1
    ldr w4, [x20, 12]
    ldp w3, w5, [x22, 16]
    cmp w4, 0
    csel w3, w3, w5, eq
    aui_call aui_round
1:  ldp x21, x22, [sp, 16]
    ldr x30, [sp, 32]
    ldp x19, x20, [sp], 64
    ret
endfunc aui_hscroll_paint
