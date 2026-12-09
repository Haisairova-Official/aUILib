/* Fixed-width glyphs. Use signed 64-bit clip and advance arithmetic,
 * and count all visited cells, including unsupported character codes. */
#include "abi.inc"
function aui_bitmap_text
    mov w8, #0
    cbz x0, .Ldone
    cbz x1, .Ldone
    cbz x2, .Ldone
    cbz x3, .Ldone
    ldr x9, [x3]
    cbz x9, .Ldone
    ldp w15, w16, [x3, #8]
    sub w9, w15, #1
    cmp w9, #32
    b.hs .Ldone
    sub w9, w16, #1
    cmp w9, #16384
    b.hs .Ldone
    ldp w9, w10, [x3, #16]
    sub w10, w10, #1
    orr w9, w9, w10
    cmp w9, #256
    b.hs .Ldone
    ldp w9, w17, [x3, #24]
    cmp w9, #0
    b.le .Ldone
    ldpsw x5, x6, [x0, #8]
    ldrsw x7, [x0, #16]
    cmp x7, x5
    b.lt .Ldone
    ldr x0, [x0]
    cbz x0, .Ldone
    ldpsw x9, x10, [x1, #8]
    cmp x9, #0
    b.le .Ldone
    cmp x10, #0
    b.le .Ldone
    ldpsw x4, x1, [x1]
    add x9, x9, x4
    add x10, x10, x1
    cmp x9, x5
    csel x5, x9, x5, lt
    cmp x10, x6
    csel x6, x10, x6, lt
    cmp x5, #0
    b.le .Ldone
    cmp x6, #0
    b.le .Ldone
.Lglyph:
    cmp x4, x5
    b.ge .Ldone
    ldrb w9, [x2, x8]
    cbz w9, .Ldone
    ldp w10, w11, [x3, #16]
    sub w9, w9, w10
    cmp w9, w11
    b.hs .Lnext
    mul w9, w9, w16
    ldr x10, [x3]
    add x9, x10, x9, lsl #2
    mov w10, #0
.Lrow:
    add x11, x1, x10
    cmp x11, x6
    b.ge .Lnext
    tbnz x11, #63, .Lskip
    mul x11, x11, x7
    ldr w12, [x9, x10, lsl #2]
    mov w13, #0
.Lbit:
    cbz w12, .Lskip
    add x14, x4, x13
    cmp x14, x5
    b.ge .Lskip
    tbnz x14, #63, .Lshift
    tbz w12, #0, .Lshift
    add x14, x14, x11
    str w17, [x0, x14, lsl #2]
.Lshift:
    lsr w12, w12, #1
    add w13, w13, #1
    cmp w13, w15
    b.lo .Lbit
.Lskip:
    add w10, w10, #1
    cmp w10, w16
    b.lo .Lrow
.Lnext:
    ldr w9, [x3, #24]
    add x4, x4, x9
    add w8, w8, #1
    cmn w8, #1
    b.vc .Lglyph
.Ldone:
    mov w0, w8
    ret
endfunc aui_bitmap_text
