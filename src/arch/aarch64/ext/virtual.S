#include "../abi.inc"
/* x0 state, x1 source, x2 count, x3 row pitch, x4 viewport,
 * x5 optional sorted ID index, x6 first dense ID, x7 maximum scroll. */
function aui_virtual_list
    cbz x0, .Lbad
    cbz x1, .Lbad
    ldp w2, w3, [x1, 16]
    tbnz w2, 31, .Lbad
    ldr w4, [x1, 24]
    sub w8, w3, 1
    cmp w8, 16384
    b.hs .Lbad
    sub w8, w4, 1
    cmp w8, 16384
    b.hs .Lbad
    cbz w2, .Lempty
    ldp x5, x6, [x1]
    cbnz x5, .Lselection
    cbz x6, .Lbad
    sub x8, x2, 1
    adds x8, x8, x6
    b.cs .Lbad
.Lselection:
    mov x17, x30
    ldr x8, [x0, 8]
    cbz x8, 1f
    bl .Llower
    cmp x9, x2
    b.hs 1f
    cmp x10, x8
    b.eq 2f
1:  str xzr, [x0, 8]
    mov w9, -1
2:  str w9, [x0, 44]
    mul x7, x2, x3
    subs x7, x7, x4
    csel x7, x7, xzr, hs
    mov x13, x7
    ldr w8, [x0, 20]
    cbnz w8, .Ldelta
    mov x13, 0
    ldr x8, [x0]
    cbz x8, .Ldelta
    bl .Llower
    ldr w11, [x0, 16]
    cmp w11, 0
    csel w11, w11, wzr, gt
    sub w12, w3, 1
    cmp w11, w12
    csel w11, w11, w12, lo
    madd x13, x9, x3, x11
    cmp x13, x7
    csel x13, x13, x7, lo
.Ldelta:
    ldrsw x8, [x1, 28]
    adds x13, x13, x8
    csel x13, x13, xzr, pl
    cmp x13, x7
    csel x13, x13, x7, lo
    cset w8, hs
    udiv x9, x13, x3
    msub x10, x9, x3, x13
    stp w10, w8, [x0, 16]        /* offset and follow */
    str w9, [x0, 32]
    add x10, x6, x9
    cbz x5, 1f
    ldr x10, [x5, x9, lsl 3]
1:  str x10, [x0]
    subs x11, x9, 2
    csel x11, x11, xzr, hs
    mul x12, x11, x3
    sub x12, x12, x13
    str w12, [x0, 40]            /* fetch origin relative to viewport */
    add x12, x13, x4
    add x12, x12, x3
    sub x12, x12, 1
    udiv x12, x12, x3
    cmp x12, x2
    csel x12, x12, x2, lo
    str w12, [x0, 36]
    add x12, x12, 2
    cmp x12, x2
    csel x12, x12, x2, lo
    stp w11, w12, [x0, 24]
    sub w0, w12, w11
    ret x17
.Lempty:
    stp xzr, xzr, [x0]
    mov w8, 1
    stp wzr, w8, [x0, 16]
    stp xzr, xzr, [x0, 24]
    mov w8, -1
    stp wzr, w8, [x0, 40]
    mov w0, 0
    ret

/* Lower bound of unsigned ID x8 -> index x9 and ID x10, if present. */
.Llower:
    mov x9, 0
    cbnz x5, .Lsparse
    subs x9, x8, x6
    csel x9, x9, xzr, hs
    csel x10, x8, x6, hs
    cmp x9, x2
    csel x9, x9, x2, lo
    ret
.Lsparse:
    mov x11, x2
1:  cmp x9, x11
    b.hs 3f
    add x12, x9, x11
    lsr x12, x12, 1
    ldr x10, [x5, x12, lsl 3]
    cmp x10, x8
    b.hs 2f
    add x9, x12, 1
    b 1b
2:  mov x11, x12
    b 1b
3:  cmp x9, x2
    b.hs 4f
    ldr x10, [x5, x9, lsl 3]
4:  ret
.Lbad:
    mov w0, -1
    ret
endfunc aui_virtual_list
