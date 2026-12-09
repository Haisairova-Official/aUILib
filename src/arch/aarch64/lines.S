#include "abi.inc"
/* Count UTF-8 leaders up to the caret; clamp a vertical move at the
 * destination line's LF or NUL. w2 (extend) survives the tail call. */
function aui_edit_line_key
    ldr x3, [x0]
    ldr w4, [x0, 12]
    ldr w5, [x0, 16]
    mov w6, 0
.Lstart:
    cbz w5, .Latstart
    sub w7, w5, 1
    ldrb w8, [x3, x7]
    cmp w8, 10
    b.eq .Latstart
    mov w5, w7
    and w8, w8, 192
    cmp w8, 128
    cinc w6, w6, ne
    b .Lstart
.Latstart:
    cmp w1, 1
    b.eq .Lmove
    cmp w1, 3
    b.ne .Lforward
    cbz w5, .Ldone
    sub w5, w5, 1
.Lprevious:
    cbz w5, .Lcolumn
    sub w7, w5, 1
    ldrb w8, [x3, x7]
    cmp w8, 10
    b.eq .Lcolumn
    mov w5, w7
    b .Lprevious
.Lforward:
    ldr w5, [x0, 16]
1:  cmp w5, w4
    b.hs 2f
    ldrb w7, [x3, x5]
    cmp w7, 10
    b.eq 2f
    add w5, w5, 1
    b 1b
2:  cmp w1, 2
    b.eq .Lmove
    cmp w1, 4
    b.ne .Ldone
    cmp w5, w4
    b.hs .Ldone
    add w5, w5, 1
.Lcolumn:
    cbz w6, .Lmove
    cmp w5, w4
    b.hs .Lmove
    ldrb w7, [x3, x5]
    cmp w7, 10
    b.eq .Lmove
    sub w6, w6, 1
1:  add w5, w5, 1
    ldrb w7, [x3, x5]
    and w7, w7, 192
    cmp w7, 128
    b.eq 1b
    b .Lcolumn
.Lmove:
    mov w1, w5
    aui_tail aui_edit_move
.Ldone:
    ret
endfunc aui_edit_line_key
