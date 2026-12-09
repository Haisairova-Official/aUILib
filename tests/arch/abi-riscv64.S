/* LP64D: preserve twelve s registers and twelve double-width fs registers. */
.text
.globl abi_probe
.type abi_probe, @function
abi_probe:
    addi sp, sp, -240
    sd a1, 16(sp)
    sd sp, 24(sp)
    sd ra, 32(sp)
    .irp n,0,1,2,3,4,5,6,7,8,9,10,11
        sd s\n, (40+8*\n)(sp)
        fsd fs\n, (136+8*\n)(sp)
        li s\n, (-16-\n)
        li t0, (-48-\n)
        fmv.d.x fs\n, t0
    .endr
    mv t0, a0
    mv t1, a1
    ld a0, 0(t1)
    ld a1, 8(t1)
    ld a2, 16(t1)
    ld a3, 24(t1)
    ld a4, 32(t1)
    ld a5, 40(t1)
    ld a6, 48(t1)
    ld a7, 56(t1)
    ld t2, 64(t1)
    ld t3, 72(t1)
    sd t2, 0(sp)
    sd t3, 8(sp)
    jalr t0
    ld t1, 16(sp)
    sd a0, 80(t1)
    li a0, 1
    ld t0, 24(sp)
    bne sp, t0, .Ldone
    .irp n,0,1,2,3,4,5,6,7,8,9,10,11
        li t0, (-16-\n)
        bne s\n, t0, .Ldone
        li t0, (-48-\n)
        fmv.x.d t1, fs\n
        bne t1, t0, .Ldone
    .endr
    li a0, 0
.Ldone:
    .irp n,0,1,2,3,4,5,6,7,8,9,10,11
        ld s\n, (40+8*\n)(sp)
        fld fs\n, (136+8*\n)(sp)
    .endr
    ld ra, 32(sp)
    addi sp, sp, 240
    ret
.size abi_probe, .-abi_probe

.globl abi_bad
.type abi_bad, @function
abi_bad:
    li s0, 0
    ret
.size abi_bad, .-abi_bad

.macro check_entry name
    .globl \name
    .type \name, @function
\name:
    andi t0, sp, 15
    bnez t0, 1f
    tail \name\()_body
1:  li a0, 0
    ret
    .size \name, .-\name
.endm
check_entry abi_ten
check_entry abi_callback
.section .note.GNU-stack,"",@progbits
