/* AAPCS64: x0 = address, w1/w2 = inclusive bounds, w3 = delta. */
.text
.p2align 2
#ifdef __APPLE__
.globl _aui_step
_aui_step:
#else
.globl aui_step
.type aui_step, %function
aui_step:
#endif
    cmp w1, w2
    b.gt .Lsame
    ldrsw x4, [x0]
    add x5, x4, w3, sxtw
    sxtw x1, w1
    sxtw x2, w2
    cmp x5, x1
    csel x5, x1, x5, lt
    cmp x5, x2
    csel x5, x2, x5, gt
    cmp x5, x4
    b.eq .Lsame
    str w5, [x0]
    mov w0, #1
    ret
.Lsame:
    mov w0, #0
    ret

#ifndef __APPLE__
.size aui_step, .-aui_step
.section .note.GNU-stack,"",%progbits
#endif
