/* x19 field, x20 event, x21 view, x22 edit, x23 composition.
 * w24 preedit length / command, w25..26 selection bounds, w27 display bytes.
 * Local storage holds a transaction or a geometry query and its measurement. */
#include "../abi.inc"
.macro geometry
    ldr x0, [x21]
    ldr w1, [x21, 24]
    mov x2, sp
    aui_call aui_text_geometry
.endm
.macro no_overlap owner, cap
    ldr x9, [\owner]
    subs x9, x9, x4
    b.lo 1f
    cmp x9, x27
    b.ls .Lno
    b 2f
1:  neg x9, x9
    ldr w10, [\owner, \cap]
    cmp x9, x10
    b.lo .Lno
2:
.endm

function aui_field
    sub sp, sp, 144
    stp x29, x30, [sp, 128]
    add x29, sp, 128
    stp x19, x20, [sp, 48]
    stp x21, x22, [sp, 64]
    stp x23, x24, [sp, 80]
    stp x25, x26, [sp, 96]
    stp x27, x28, [sp, 112]
    cbz x0, .Lno
    cbz x1, .Lno
    mov x19, x0
    mov x20, x1
    mov x21, x2
    ldp x22, x23, [x19]
    cbz x22, .Lno
    cbz x23, .Lno
    ldr w3, [x23, 16]
    cmp w3, 0
    b.le .Lno
    ldr x3, [x22]
    cbz x3, .Lno
    ldp w4, w27, [x22, 8]
    cmp w4, 0
    b.le .Lno
    cmp w27, w4
    b.hs .Lno
    ldrb w4, [x3, x27]
    cbnz w4, .Lno
    ldp w3, w4, [x22, 16]
    cmp w3, w4
    csel w25, w3, w4, lo
    csel w26, w3, w4, hi
    cmp w26, w27
    b.hi .Lno
    ldr x3, [x23]
    cbz x3, .Lno
    ldp w4, w24, [x23, 20]
    cmp w4, 0
    b.le .Lno
    cmp w24, w4
    b.hs .Lno
    ldrb w4, [x3, x24]
    cbnz w4, .Lno
    cbz w24, 2f
    ldp w3, w4, [x23, 28]
    and w5, w3, w4
    cmn w5, 1
    b.eq 1f
    cmp w3, w24
    b.hi .Lno
    cmp w4, w24
    b.hi .Lno
1:  sub w27, w27, w26
    add w27, w27, w25
    add w27, w27, w24
    tbnz w27, 31, .Lno
2:  ldr w0, [x20]
    cmp w0, 1
    b.eq .Lfocus
    cmp w0, 2
    b.eq .Lblur
    cmp w0, 5
    b.eq .Lrelease
    cmp w0, 8
    b.eq .Ldescription
    cmp w0, 6
    b.eq .Lkey
    cmp w0, 7
    b.eq .Lchange
    ldp w1, w2, [x19, 24]
    sub w1, w1, 1
    sub w2, w2, 1
    cmp w1, 16384
    b.hs .Lno
    cmp w2, 16384
    b.hs .Lno
    cmp w0, 9
    b.eq .Ldescription
    cmp w0, 3
    b.eq .Ldown
    cmp w0, 4
    b.ne .Lno
    ldp w3, w4, [x19, 32]
    cbz w3, .Lno
    cbz w4, .Lno
    b .Lhit
.Ldown:
    ldp w3, w4, [x20, 4]
    ldp w5, w6, [x19, 16]
    sub w3, w3, w5
    sub w4, w4, w6
    cmp w3, w1
    b.hi .Lblur
    cmp w4, w2
    b.hi .Lblur
.Lhit:
    cbz x21, .Lno
    ldr x3, [x21]
    cbz x3, .Lno
    ldr w4, [x21, 24]
    cmp w4, 0
    b.le .Lno
    ldr w2, [x3, 12]
    ldr w1, [x20, 4]
    mov w4, 65536
    cmp w1, w4
    csel w1, w1, w4, lt
    neg w4, w4
    cmp w1, w4
    csel w1, w1, w4, gt
    ldr w3, [x19, 16]
    ldr w4, [x22, 24]
    sub w1, w1, w3
    add w1, w1, w4
    mov w0, 2
    stp w0, w1, [sp]
    str w2, [sp, 8]
    geometry
    cmp w0, w27
    b.hi .Lno
    cbz w24, 1f
    cmp w0, w25
    b.ls 1f
    add w3, w25, w24
    subs w0, w0, w3
    add w0, w0, w26
    csel w0, w0, w25, hs
1:  ldr w1, [x20]
    cmp w1, 4
    b.eq .Lextend
.Lshift:
    mov w1, w0
    ldr w2, [x20, 16]
    tbz w2, 0, .Lselect
.Lextend:
    ldr w1, [x22, 20]
.Lselect:
    stp w0, w1, [sp, 32]
    mov w24, 3
    b .Llocal
.Lblur:
    ldr w0, [x19, 32]
    cbz w0, .Lno
.Lcancel:
    mov w24, 4
.Llocal:
    ldr x0, [x23, 8]
    str x0, [sp, 8]
    ldr w0, [x23, 16]
    stp w0, w24, [sp, 16]
    mov x2, sp
    b .Lsubmit
.Lchange:
    ldr w0, [x19, 32]
    cbz w0, .Lno
    ldr x2, [x20, 24]
    cbz x2, .Lno
    ldr w24, [x2, 20]
.Lsubmit:
    mov x0, x22
    mov x1, x23
    aui_call aui_transaction
    cmp w0, 1
    b.ne .Ldone
    ldr w1, [x20]
    cmp w1, 3
    b.ne 1f
    cmp w24, 4
    b.eq .Lunfocus
    b .Lcapture
1:  cmp w1, 4
    b.eq .Lcapture
    cmp w1, 2
    b.eq .Lunfocus
    cmp w24, 2
    b.eq .Lmutated
    cmp w24, 5
    b.eq .Lmutated
    b .Lrelease
.Lcapture:
    mov w0, 1
    str w0, [x19, 36]
.Lfocus:
    mov w0, 1
    str w0, [x19, 32]
    b .Ldone
.Lunfocus:
    str wzr, [x19, 32]
.Lrelease:
    str wzr, [x19, 36]
    b .Lok
.Lmutated:
    str wzr, [x19, 36]
    mov w0, 2
    b .Ldone

.Lkey:
    ldr w0, [x19, 32]
    cbz w0, .Lno
    ldp w0, w1, [x20, 12]
    cmp w0, 27
    b.eq .Lcancel
    cbnz w24, .Lno
    tbz w1, 1, .Lcommand
    orr w0, w0, 32
    cmp w0, 'a'
    b.eq .Lall
    cmp w0, 'v'
    b.eq .Lpaste
    cmp w0, 'y'
    b.eq .Lredo
    cmp w0, 'z'
    b.eq .Lundo
    cmp w25, w26
    b.eq .Lno
    cmp w0, 'c'
    b.eq .Lcopy
    cmp w0, 'x'
    b.ne .Lno
    mov w0, 4
    b .Ldone
.Lcopy:
    mov w0, 3
    b .Ldone
.Lpaste:
    mov w0, 5
    b .Ldone
.Lundo:
    tbnz w1, 0, .Lredo
    mov w0, 6
    b .Ldone
.Lredo:
    mov w0, 7
    b .Ldone
.Lall:
    mov w0, 7
.Lcommand:
    sub w2, w0, 1
    cmp w2, 6
    b.hi .Lno
    ldr x2, [x23, 8]
    cmn x2, 1
    b.eq .Lno
    mov w24, w0
    cbz x21, .Lscalar
    ldr x2, [x21]
    cbz x2, .Lscalar
    ldr w3, [x21, 24]
    cmp w3, 0
    b.le .Lscalar
    cmp w24, 7
    b.eq .Lscalar
    sub w4, w24, 3
    cmp w4, 1
    b.ls .Lscalar
    cmp w25, w26
    b.eq 1f
    cmp w24, 2
    b.hi .Lscalar
    tbz w1, 0, .Lscalar
1:  ldr w4, [x22, 16]
    tst w24, 1
    csel w0, wzr, w27, ne
2:  mov x5, 0
3:  ldr w6, [x2, x5]
    cmp w6, w27
    b.hi .Lno
    tbz w24, 0, 4f
    cmp w6, w4
    b.hs 5f
    cmp w6, w0
    csel w0, w6, w0, hi
    b 5f
4:  cmp w6, w4
    b.ls 5f
    cmp w6, w0
    csel w0, w6, w0, lo
5:  add x5, x5, 4
    cmp x5, 8
    b.lo 3b
    add x2, x2, 24
    subs w3, w3, 1
    b.ne 2b
    cmp w24, 2
    b.ls .Lshift
    subs w0, w0, w4
    b.eq .Lok
    cneg w1, w0, mi
    csel w2, w1, wzr, mi
    csel w3, w0, wzr, pl
    stp w2, w3, [sp, 24]
    ldr x0, [x23]
    str x0, [sp]
    mov w24, 2
    b .Llocal
.Lscalar:
    mov x0, x22
    mov w1, w24
    ldr w2, [x20, 16]
    and w2, w2, 1
    aui_call aui_edit_key
    ldr x0, [x23, 8]
    add x0, x0, 1
    str x0, [x23, 8]
    ldr w0, [x22, 12]
    cmp w0, w27
    b.ne .Lmutated
    b .Lrelease

.Ldescription:
    cbz x21, .Lno
    str w27, [x21, 36]
    ldr w3, [x19, 32]
    cbnz w24, 1f
    ldp w1, w2, [x22, 16]
    mov w4, -1
    stp w4, w4, [x21, 68]
    b 3f
1:  add w4, w25, w24
    stp w25, w4, [x21, 68]
    ldp w1, w2, [x23, 28]
    tbz w1, 31, 2f
    mov w1, 0
    mov w2, 0
    mov w3, 0
2:  add w1, w1, w25
    add w2, w2, w25
3:  stp w1, w2, [x21, 60]
    str w3, [x21, 76]
    ldr w0, [x20]
    cmp w0, 9
    b.eq .Llayout
    ldr x4, [x21, 16]
    ldr w5, [x21, 32]
    cbnz x4, 4f
    cbnz w5, .Lno
    b .Lok
4:  cmp w5, w27
    b.le .Lno
    no_overlap x22, 8
    no_overlap x23, 20
    ldr x5, [x22]
    mov w6, w27
    cbz w24, 7f
    mov w6, w25
    cbz w6, 5f
1:  ldrb w7, [x5], 1
    strb w7, [x4], 1
    subs w6, w6, 1
    b.ne 1b
5:  ldr x5, [x23]
6:  ldrb w7, [x5], 1
    strb w7, [x4], 1
    subs w24, w24, 1
    b.ne 6b
    ldr x5, [x22]
    add x5, x5, x26
    ldr w6, [x22, 12]
    sub w6, w6, w26
7:  ldrb w7, [x5], 1
    strb w7, [x4], 1
    subs w6, w6, 1
    b.hs 7b
    b .Lok

.Llayout:
    mov w0, 3
    ldr w2, [x20, 20]
    mov w3, 1
    add x4, x21, 40
    stp w0, w1, [sp]
    stp w2, w3, [sp, 8]
    str x4, [sp, 16]
    geometry
    cmp w0, 1
    b.ne .Lno
    mov w0, 4
    ldp w1, w2, [x21, 60]
    ldr w3, [x21, 28]
    ldr x4, [x21, 8]
    stp w0, w1, [sp]
    stp w2, w3, [sp, 8]
    str x4, [sp, 16]
    geometry
    tbnz w0, 31, .Lno
    str w0, [x21, 56]
    ldr w1, [x21, 28]
    cmp w0, w1
    csel w24, w0, w1, lt
    mov w0, 1
    str w0, [sp]
    str w0, [sp, 12]
    add x1, sp, 24
    str x1, [sp, 16]
    geometry
    ldr w1, [sp, 24]
    ldr w2, [sp, 32]
    add w1, w1, w2
    ldr w2, [x19, 24]
    sub w1, w1, w2
    adds w1, w1, 1
    csel w1, w1, wzr, pl
    ldr w3, [x22, 24]
    cmp w1, w3
    csel w1, w1, w3, lt
    str w1, [x22, 24]
    ldr w1, [x21, 40]
    mov x0, x22
    aui_call aui_edit_reveal
    add x0, x21, 40
    ldr x1, [x21, 8]
.Lrect:
    ldr w2, [x0]
    ldr w3, [x22, 24]
    sub w2, w2, w3
    mov x4, x19
    mov x5, x0
.Laxis:
    ldr w6, [x4, 24]
    ldr w7, [x5, 8]
    add w7, w2, w7
    cmp w7, w6
    csel w7, w7, w6, lt
    cmp w2, 0
    csel w2, w2, wzr, ge
    cmp w2, w6
    csel w2, w2, w6, lt
    subs w7, w7, w2
    csel w7, w7, wzr, ge
    ldr w8, [x4, 16]
    add w2, w2, w8
    str w2, [x5]
    str w7, [x5, 8]
    cmp x4, x19
    b.ne 1f
    add x4, x4, 4
    add x5, x5, 4
    ldr w2, [x5]
    b .Laxis
1:  cbz w24, .Lok
    sub w24, w24, 1
    mov x0, x1
    add x1, x1, 16
    b .Lrect
.Lno:
    mov w0, 0
    b .Ldone
.Lok:
    mov w0, 1
.Ldone:
    ldp x19, x20, [sp, 48]
    ldp x21, x22, [sp, 64]
    ldp x23, x24, [sp, 80]
    ldp x25, x26, [sp, 96]
    ldp x27, x28, [sp, 112]
    ldp x29, x30, [sp, 128]
    add sp, sp, 144
    ret
endfunc aui_field
