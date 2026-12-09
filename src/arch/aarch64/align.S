#include "abi.inc"
/* Load both axes before changing the output, even for aliased rectangles. */
function aui_align
    cmp w2, 3
    ccmp w3, 3, 2, ls
    b.hi 1f
    ldp w4, w5, [x0, 8]
    ldp w6, w7, [x1, 8]
    mov w8, 16384
    cmp w4, w8
    ccmp w5, w8, 2, ls
    ccmp w6, w8, 2, ls
    ccmp w7, w8, 2, ls
    b.hi 1f
    ldp w8, w9, [x0]
    cmp w6, w4
    ccmp w2, 3, 2, lo
    csel w6, w6, w4, lo
    cmp w7, w5
    ccmp w3, 3, 2, lo
    csel w7, w7, w5, lo
    sub w4, w4, w6
    sub w5, w5, w7
    mul w4, w4, w2
    mul w5, w5, w3
    add w8, w8, w4, lsr 1
    add w9, w9, w5, lsr 1
    stp w8, w9, [x1]
    stp w6, w7, [x1, 8]
    mov w0, 1
    ret
1:  mov w0, 0
    ret
endfunc aui_align
