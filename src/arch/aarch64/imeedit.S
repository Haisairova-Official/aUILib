#include "abi.inc"
/* Reject split code points before and after extending the selection. */
.macro boundary index
    ldrb w10, [x4, \index]
    and w10, w10, 192
    cmp w10, 128
    b.eq .Lbad
.endm

function aui_edit_apply_ime
    cbz x0, .Lbad
    cbz x3, .Lbad
    ldr x4, [x0]
    cbz x4, .Lbad
    ldp w5, w6, [x0, 8]
    cmp w5, 0
    b.le .Lbad
    cmp w6, w5
    b.hs .Lbad
    ldrb w7, [x4, x6]
    cbnz w7, .Lbad
    /* A commit preceding the buffer is valid only if it terminates
     * before the first buffer byte. Examine at most capacity bytes. */
    subs x7, x3, x4
    b.lo .Lprefix
    cmp x7, x5
    b.lo .Lbad
    b .Lrange
.Lprefix:
    neg x7, x7
    cmp x7, x5
    b.hs .Lrange
    mov x8, x3
1:  ldrb w9, [x8], 1
    cbz w9, .Lrange
    cmp x8, x4
    b.ne 1b
    b .Lbad
.Lrange:
    ldp w7, w8, [x0, 16]
    cmp w7, w8
    csel w9, w7, w8, lo
    csel w8, w7, w8, hi
    cmp w8, w6
    b.hi .Lbad
    boundary x9
    boundary x8
    cmp w1, w9
    b.hi .Lbad
    sub w7, w6, w8
    cmp w2, w7
    b.hi .Lbad
    sub w9, w9, w1
    add w8, w8, w2
    boundary x9
    boundary x8

    /* Insertion validates the commit before writing. Publish the snapshot's
     * length and selection only on success, leaving scroll offset intact. */
    sub sp, sp, 48
    stp x0, x30, [sp, 32]
    str x4, [sp]
    stp w5, w6, [sp, 8]
    stp w9, w8, [sp, 16]
    str xzr, [sp, 24]
    mov x0, sp
    mov x1, x3
    aui_call aui_edit_insert
    ldp x1, x30, [sp, 32]
    cbz w0, 1f
    ldr w2, [sp, 12]
    ldr x3, [sp, 16]
    str w2, [x1, 12]
    str x3, [x1, 16]
1:  add sp, sp, 48
    ret
.Lbad:
    mov w0, 0
    ret
endfunc aui_edit_apply_ime
