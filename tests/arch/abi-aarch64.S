/* AAPCS64: x19..x29 and the low 64 bits of v8..v15 are callee-saved. */
.text
.globl abi_probe
.type abi_probe, %function
abi_probe:
    sub sp, sp, 192
    mov x9, sp
    stp x1, x9, [sp, 16]
    stp x19, x20, [sp, 32]
    stp x21, x22, [sp, 48]
    stp x23, x24, [sp, 64]
    stp x25, x26, [sp, 80]
    stp x27, x28, [sp, 96]
    stp x29, x30, [sp, 112]
    stp d8, d9, [sp, 128]
    stp d10, d11, [sp, 144]
    stp d12, d13, [sp, 160]
    stp d14, d15, [sp, 176]
    .irp n,19,20,21,22,23,24,25,26,27,28,29
        mov x\n, #-\n
    .endr
    .irp n,8,9,10,11,12,13,14,15
        mov x9, #-\n
        fmov d\n, x9
    .endr
    mov x10, x0
    mov x9, x1
    ldp x0, x1, [x9]
    ldp x2, x3, [x9, 16]
    ldp x4, x5, [x9, 32]
    ldp x6, x7, [x9, 48]
    ldp x11, x12, [x9, 64]
    stp x11, x12, [sp]
    blr x10
    ldp x9, x10, [sp, 16]
    str x0, [x9, 80]
    mov w0, 1
    cmp sp, x10
    b.ne .Ldone
    .irp n,19,20,21,22,23,24,25,26,27,28,29
        cmn x\n, #\n
        b.ne .Ldone
    .endr
    .irp n,8,9,10,11,12,13,14,15
        fmov x9, d\n
        cmn x9, #\n
        b.ne .Ldone
    .endr
    mov w0, 0
.Ldone:
    ldp x19, x20, [sp, 32]
    ldp x21, x22, [sp, 48]
    ldp x23, x24, [sp, 64]
    ldp x25, x26, [sp, 80]
    ldp x27, x28, [sp, 96]
    ldp x29, x30, [sp, 112]
    ldp d8, d9, [sp, 128]
    ldp d10, d11, [sp, 144]
    ldp d12, d13, [sp, 160]
    ldp d14, d15, [sp, 176]
    add sp, sp, 192
    ret
.size abi_probe, .-abi_probe

.globl abi_bad
.type abi_bad, %function
abi_bad:
    mov x19, 0
    ret
.size abi_bad, .-abi_bad

.macro check_entry name
    .globl \name
    .type \name, %function
\name:
    mov x9, sp
    tst x9, 15
    b.ne 1f
    b \name\()_body
1:  mov x0, 0
    ret
    .size \name, .-\name
.endm
check_entry abi_ten
check_entry abi_callback
.section .note.GNU-stack,"",%progbits
