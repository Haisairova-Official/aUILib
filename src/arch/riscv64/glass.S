#include "abi.inc"
/* First render the blurred panel into the packed layer. A second packed
 * buffer holds corner coverage while blending into the strided canvas. */
function aui_glass
    beqz a0, .Lfail
    beqz a1, .Lfail
    beqz a5, .Lfail
    beqz a6, .Lfail
    beq a5, a6, .Lfail
    ld a7, 0(a0)
    beqz a7, .Lfail
    beq a7, a5, .Lfail
    beq a7, a6, .Lfail
    lw t0, 8(a0)
    lw t1, 12(a0)
    lw t2, 16(a0)
    blt t2, t0, .Lfail
    addi t0, t0, -1
    addi t1, t1, -1
    or t3, t0, t1
    srli t3, t3, 14
    bnez t3, .Lfail
    lw t3, 0(a1)
    lw t4, 4(a1)
    bgtu t3, t0, .Lfail
    bgtu t4, t1, .Lfail
    sub t0, t0, t3
    sub t1, t1, t4
    lw t5, 8(a1)
    lw t6, 12(a1)
    addi a0, t5, -1
    bgtu a0, t0, .Lfail
    addi a0, t6, -1
    bgtu a0, t1, .Lfail

    addi sp, sp, -128
    sd ra, 120(sp)
    sd s0, 112(sp)
    sd s1, 104(sp)
    sd s2, 96(sp)
    sd s3, 88(sp)
    sd s4, 80(sp)
    sd s5, 72(sp)
    sd s6, 64(sp)
    sd s7, 56(sp)
    sd s8, 48(sp)
    mul t4, t4, t2
    add t3, t3, t4
    slli t3, t3, 2
    add s0, a7, t3
    mv s1, a5
    mv s2, a6
    mv s3, t5
    mv s4, t6
    sub s5, t2, t5
    slli s5, s5, 2
    mv s6, a2
    mv s7, a3
    mv s8, a4
    mv t0, s0
    mv t1, s4
.Lcopy:
    mv t2, s3
1:  lw t3, 0(t0)
    sw t3, 0(a5)
    addi t0, t0, 4
    addi a5, a5, 4
    addi t2, t2, -1
    bnez t2, 1b
    add t0, t0, s5
    addi t1, t1, -1
    bnez t1, .Lcopy
    .rept 2
        mv a0, s1
        mv a1, s2
        mv a2, s3
        mv a3, s4
        mv a4, s7
        call aui_blur
    .endr
    sd s1, 0(sp)
    sw s3, 8(sp)
    sw s4, 12(sp)
    sw s3, 16(sp)
    sd zero, 24(sp)
    sw s3, 32(sp)
    sw s4, 36(sp)
    mv a0, sp
    addi a1, sp, 24
    li a2, 0
    mv a3, s8
    call aui_round
    mul t0, s3, s4
    mv t1, s2
    li t2, -16777216
1:  sw t2, 0(t1)
    addi t1, t1, 4
    addi t0, t0, -1
    bnez t0, 1b
    sd s2, 0(sp)
    mv a0, sp
    addi a1, sp, 24
    mv a2, s6
    li a3, -1
    call aui_round

    li a0, 0x0080008000800080
    li a1, 0x00ff00ff00ff00ff
    li a2, 255
.Lrow:
    mv t0, s3
.Lpixel:
    lbu t1, 0(s2)
    beqz t1, .Lskip
    lwu t2, 0(s1)
    beq t1, a2, .Lwrite
    lwu t3, 0(s0)
    slli t4, t2, 24
    or t2, t2, t4
    and t2, t2, a1
    slli t4, t3, 24
    or t3, t3, t4
    and t3, t3, a1
    sub t4, a2, t1
    mul t2, t2, t1
    mul t3, t3, t4
    add t2, t2, t3
    add t2, t2, a0
    srli t3, t2, 8
    and t3, t3, a1
    add t2, t2, t3
    srli t2, t2, 8
    and t2, t2, a1
    srli t3, t2, 24
    or t2, t2, t3
.Lwrite:
    sw t2, 0(s0)
.Lskip:
    addi s0, s0, 4
    addi s1, s1, 4
    addi s2, s2, 4
    addi t0, t0, -1
    bnez t0, .Lpixel
    add s0, s0, s5
    addi s4, s4, -1
    bnez s4, .Lrow
    li a0, 1
    ld ra, 120(sp)
    ld s0, 112(sp)
    ld s1, 104(sp)
    ld s2, 96(sp)
    ld s3, 88(sp)
    ld s4, 80(sp)
    ld s5, 72(sp)
    ld s6, 64(sp)
    ld s7, 56(sp)
    ld s8, 48(sp)
    addi sp, sp, 128
    ret
.Lfail:
    li a0, 0
    ret
endfunc aui_glass
