#include "../abi.inc"
/* Use temporary popup geometry until a full row fits. Keep focus only
 * during an open menu, including when the host updates its geometry. */
function aui_menu
    sub sp, sp, 80
    stp x19, x20, [sp, 16]
    stp x21, x22, [sp, 32]
    stp x23, x24, [sp, 48]
    str x30, [sp, 64]
    cbz x0, .Lignore
    cbz x1, .Lignore
    cbz x2, .Lignore
    cbz x3, .Lignore
    mov x19, x0
    mov x20, x1
    mov x21, x2
    mov x22, x3
    ldr w23, [x21]
    add w9, w23, 9
    cmp w9, 8
    b.hi .Lignore
    cmn w23, 5
    b.eq .Lcancel
    cmn w23, 8
    b.eq .Lcancel
    ldr w9, [x19, 8]
    cbnz w9, .Lmeasure
    cmn w23, 1
    b.eq .Lmeasure
    cmn w23, 7
    b.ne .Lignore
    ldp w9, w10, [x21, 4]
    ldp w11, w12, [x20, 16]
    sub w9, w9, w11
    sub w10, w10, w12
    ldp w11, w12, [x20, 24]
    cmp w9, w11
    ccmp w10, w12, 2, lo
    b.hs .Lignore
    mov w23, -1

.Lmeasure:
    ldp w9, w10, [x20, 40]
    sub w11, w9, 1
    cmp w11, 63
    b.hi .Lcancel
    neg w11, w9
    mov x24, -1
    lsr x24, x24, x11
    ldr x11, [x20, 32]
    ands x24, x24, x11
    b.eq .Lcancel
    sub w11, w10, 1
    cmp w11, 16384
    b.hs .Lcancel
    mul w10, w10, w9
    ldp w11, w12, [x20, 24]
    cmp w11, 16384
    b.hi .Lcancel
    cmp w12, 16384
    b.hi .Lcancel
    ldp w9, w3, [x20, 48]
    cmp w3, 16384
    b.hi .Lcancel
    cmp w9, 0
    csel w9, w9, w11, ne
    sub w11, w9, 1
    cmp w11, 16384
    b.hs .Lcancel
    stp w9, w10, [sp, 8]
    mov x0, x20
    add x1, x20, 16
    mov x2, sp
    aui_call aui_popup
    cbz w0, .Lcancel
    ldr w9, [sp, 12]
    ldr w10, [x20, 44]
    udiv w11, w9, w10
    cbz w11, .Lcancel
    mul w12, w11, w10
    str w12, [sp, 12]
    tbz w0, 31, 1f
    ldr w10, [sp, 4]
    sub w9, w9, w12
    add w10, w10, w9
    str w10, [sp, 4]
1:  str w11, [x19, 36]
    ldr q0, [sp]
    str q0, [x19, 16]
    ldr w9, [x19, 8]
    cbnz w9, 2f
    ldr w9, [x22]
    str w9, [x19, 12]
    str wzr, [x19, 32]
2:  ldr w9, [x20, 56]
    str w9, [x22]
    cmn w23, 4
    b.lt .Lrefresh
    mov x0, x19
    mov x1, x24
    mov w2, w23
    aui_call aui_select
    ldr w9, [x19, 8]
    cbz w9, .Lactivated
.Lrefresh:
    ldr w9, [x19, 4]
    cmp w9, 63
    b.hi 1f
    lsr x10, x24, x9
    tbnz x10, 0, .Lreveal
1:  mov x0, x19
    mov x1, x24
    mov w2, -1
    aui_call aui_select
    ldr w9, [x19, 4]
.Lreveal:
    ldr w10, [x20, 40]
    ldp w11, w12, [x19, 32]
    sub w10, w10, w12
    cmp w11, w10
    csel w11, w11, w10, lo
    cmp w11, w9
    csel w11, w11, w9, lo
    add w9, w9, 1
    sub w9, w9, w12
    cmp w11, w9
    csel w11, w9, w11, lt
    str w11, [x19, 32]
    cmn w23, 6
    b.eq .Lpoint
    cmn w23, 7
    b.ne .Lhandled
.Lpoint:
    ldp w9, w10, [x21, 4]
    ldp w12, w13, [x19, 16]
    sub w9, w9, w12
    sub w10, w10, w13
    ldp w12, w13, [x19, 24]
    cmp w9, w12
    ccmp w10, w13, 2, lo
    b.hs .Loutside
    ldr w9, [x20, 44]
    udiv w10, w10, w9
    add w2, w10, w11
    lsr x9, x24, x2
    tbz x9, 0, .Lhandled
    cmn w23, 7
    b.eq 1f
    str w2, [x19, 4]
    b .Lhandled
1:  mov x0, x19
    mov x1, x24
    aui_call aui_select
.Lactivated:
    ldr w0, [x19]
    add w0, w0, 1
    b .Lrestore
.Loutside:
    cmn w23, 7
    b.ne .Lhandled
.Lcancel:
    ldr w9, [x19, 8]
    cbz w9, .Lignore
    mov x0, x19
    mov x1, xzr
    mov w2, -5
    aui_call aui_select
    mov w0, -2
.Lrestore:
    ldr w9, [x19, 12]
    str w9, [x22]
    stp wzr, wzr, [x19, 32]
    b .Ldone
.Lhandled:
    mov w0, -1
    b .Ldone
.Lignore:
    mov w0, 0
.Ldone:
    ldr x30, [sp, 64]
    ldp x23, x24, [sp, 48]
    ldp x21, x22, [sp, 32]
    ldp x19, x20, [sp, 16]
    add sp, sp, 80
    ret
endfunc aui_menu
