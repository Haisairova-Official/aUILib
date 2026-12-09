#include "../abi.inc"
/* x19 model, x20 event, x21 editor, x22 composition, x23 change, w24 kind.
 * sp[0..39] is a Geometry with a caret rectangle or a SELECT change. */
.macro multi_geom
    ldr x0, [x19, 24]
    ldr w1, [x19, 40]
    mov x2, sp
    aui_call aui_text_geometry
.endm
.macro multi_history command
    ldr x0, [x19, 16]
    mov x1, x21
    mov x2, x22
    mov w3, \command
    aui_call aui_history
.endm
.macro multi_tx
    mov x0, x21
    mov x1, x22
    mov x2, x23
    aui_call aui_transaction
.endm

function aui_multi_edit
    sub sp, sp, 112
    stp x29, x30, [sp, 96]
    add x29, sp, 96
    stp x19, x20, [sp, 48]
    stp x21, x22, [sp, 64]
    stp x23, x24, [sp, 80]
    cbz x0, .Lreject
    cbz x1, .Lreject
    mov x19, x0
    mov x20, x1
    ldr w24, [x20]
    cmp w24, 1
    b.ne .Ldispatch
    ldr x0, [x19, 24]
    ldr w1, [x19, 40]
    ldr x2, [x19, 32]
    add x3, x19, 44
    aui_call aui_soft_wrap
    b .Ldone
.Ldispatch:
    ldp x21, x22, [x19]
    cbz x21, .Lreject
    cbz x22, .Lreject
    cmp w24, 2
    b.eq .Lchange
    b.lo .Lreject
    cmp w24, 4
    b.hi .Lview
    multi_history w24
    b .Ldone

.Lchange:
    ldr x23, [x20, 32]
    cbz x23, .Lreject
    ldr w3, [x23, 20]
    cmp w3, 5
    b.eq .Lpaste
    cmp w3, 2
    b.eq .Lbegin
    multi_tx
    b .Ldone
.Lpaste:
    ldr w3, [x22, 16]
    ldr w4, [x23, 16]
    cmp w3, w4
    b.ne .Lstale
    ldr x3, [x22, 8]
    ldr x4, [x23, 8]
    cmp x3, x4
    b.ne .Lstale
    ldr w4, [x22, 24]
    cbnz w4, .Lstale
    cmn x3, 1
    b.eq .Lreject
    ldr x4, [x23, 24]
    cbnz x4, .Lreject
    ldp w3, w4, [x21, 8]
    ldp w5, w6, [x21, 16]
    cmp w5, w4
    b.hi .Lreject
    cmp w6, w4
    b.hi .Lreject
    ldr x4, [x23]
    ldr x5, [x21]
    sub x4, x4, x5
    cmp x4, x3
    b.lo .Lreject
.Lbegin:
    multi_history 1
    cbz w0, .Ldone
    ldr w3, [x23, 20]
    cmp w3, 5
    b.eq .Llines
    multi_tx
    b .Lend
.Llines:
    mov x0, x21
    ldr x1, [x23]
    aui_call aui_edit_insert_lines
    cbz w0, .Lend
    ldr x3, [x22, 8]
    add x3, x3, 1
    str x3, [x22, 8]
    stp wzr, wzr, [x22, 28]
.Lend:
    mov w24, w0
    multi_history 2
    mov w0, w24
    b .Ldone

.Lview:
    cmp w24, 9
    b.hi .Lreject
    ldr w3, [x20, 20]
    str w3, [sp, 12]
    ldr x3, [x20, 24]
    str x3, [sp, 16]
    ldp w4, w5, [x21, 16]
    stp w4, w5, [sp, 4]
    mov w3, 4
    str w3, [sp]
    cmp w24, 5
    b.eq .Lrects
    mov w3, 3
    str w3, [sp]
    ldr w3, [x20, 16]
    str w3, [sp, 8]
    cmp w24, 6
    b.eq .Lrects
    ldr w3, [x22, 24]
    cbnz w3, .Lreject
    ldp w4, w5, [x20, 4]
    cmp w24, 7
    b.eq .Lhit
    mov w3, 1
    str w3, [sp, 12]
    add x3, sp, 24
    str x3, [sp, 16]
    multi_geom
    cmp w0, 1
    b.ne .Lreject
    ldp w4, w5, [sp, 24]
    ldr w6, [sp, 36]
    cmp w24, 8
    csinv w6, w6, wzr, ne
    add w5, w5, w6
.Lhit:
    stp w4, w5, [sp, 4]
    mov w3, 2
    str w3, [sp]
    multi_geom
    tbnz w0, 31, .Lreject
    mov x23, sp
    ldr w3, [x20, 12]
    ldr w4, [x21, 20]
    cmp w3, 0
    csel w4, w0, w4, eq
    stp w0, w4, [sp, 32]
    ldr x3, [x22, 8]
    str x3, [sp, 8]
    ldr w3, [x22, 16]
    mov w4, 3
    stp w3, w4, [sp, 16]
    multi_tx
    b .Ldone
.Lrects:
    multi_geom
    b .Ldone
.Lstale:
    mov w0, -1
    b .Ldone
.Lreject:
    mov w0, 0
.Ldone:
    ldp x19, x20, [sp, 48]
    ldp x21, x22, [sp, 64]
    ldp x23, x24, [sp, 80]
    ldp x29, x30, [sp, 96]
    add sp, sp, 112
    ret
endfunc aui_multi_edit
