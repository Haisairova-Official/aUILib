/* Byte-indexed, low bit first. No code runs outside the clipped surface. */
#include "abi.inc"
function aui_bitmap_text
    li t0, 0
    beqz a0, .Ldone
    beqz a1, .Ldone
    beqz a2, .Ldone
    beqz a3, .Ldone
    ld t1, 0(a3)
    beqz t1, .Ldone
    lw t1, 8(a3)
    addi t1, t1, -1
    srli t1, t1, 5
    bnez t1, .Ldone
    lw t1, 12(a3)
    addi t1, t1, -1
    srli t1, t1, 14
    bnez t1, .Ldone
    lw t1, 16(a3)
    lw t2, 20(a3)
    addi t2, t2, -1
    or t1, t1, t2
    srli t1, t1, 8
    bnez t1, .Ldone
    lw t1, 24(a3)
    blez t1, .Ldone
    lw a5, 8(a0)
    lw a6, 12(a0)
    lw a7, 16(a0)
    blt a7, a5, .Ldone
    ld a0, 0(a0)
    beqz a0, .Ldone
    lw t1, 8(a1)
    lw t2, 12(a1)
    blez t1, .Ldone
    blez t2, .Ldone
    lw a4, 0(a1)
    lw a1, 4(a1)
    add t1, t1, a4
    add t2, t2, a1
    ble a5, t1, 1f
    mv a5, t1
1:  ble a6, t2, 2f
    mv a6, t2
2:  blez a5, .Ldone
    blez a6, .Ldone
    addi sp, sp, -32
    sd s0, 0(sp)
    sd s1, 8(sp)
    sd s2, 16(sp)
    sd s3, 24(sp)
    lw s0, 8(a3)
    lw s1, 12(a3)
    lw s2, 28(a3)
    li s3, 2147483647
.Lglyph:
    bge a4, a5, .Lrestore
    add t1, a2, t0
    lbu t1, 0(t1)
    beqz t1, .Lrestore
    lw t2, 16(a3)
    lw t3, 20(a3)
    sub t1, t1, t2
    bgeu t1, t3, .Lnext
    mul t1, t1, s1
    slli t1, t1, 2
    ld t2, 0(a3)
    add t1, t1, t2
    li t2, 0
.Lrow:
    add t3, a1, t2
    bge t3, a6, .Lnext
    bltz t3, .Lskip
    mul t3, t3, a7
    lwu t4, 0(t1)
    li t5, 0
.Lbit:
    beqz t4, .Lskip
    add t6, a4, t5
    bge t6, a5, .Lskip
    bltz t6, .Lshift
    andi t6, t4, 1
    beqz t6, .Lshift
    add t6, a4, t5
    add t6, t6, t3
    slli t6, t6, 2
    add t6, t6, a0
    sw s2, 0(t6)
.Lshift:
    srli t4, t4, 1
    addi t5, t5, 1
    blt t5, s0, .Lbit
.Lskip:
    addi t1, t1, 4
    addi t2, t2, 1
    blt t2, s1, .Lrow
.Lnext:
    lw t1, 24(a3)
    add a4, a4, t1
    addi t0, t0, 1
    blt t0, s3, .Lglyph
.Lrestore:
    ld s0, 0(sp)
    ld s1, 8(sp)
    ld s2, 16(sp)
    ld s3, 24(sp)
    addi sp, sp, 32
.Ldone:
    mv a0, t0
    ret
endfunc aui_bitmap_text
