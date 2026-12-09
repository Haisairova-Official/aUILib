#include "../abi.inc"
/* No output until the complete line scan has proved both axes fit. */
function aui_flex
    addi sp, sp, -96
    sd s0, 0(sp)
    sd s1, 8(sp)
    sd s2, 16(sp)
    sd s3, 24(sp)
    sd s4, 32(sp)
    sd s5, 40(sp)
    sd s6, 48(sp)
    sd s7, 56(sp)
    sd s8, 64(sp)
    sd s9, 72(sp)
    sd s10, 80(sp)
    sd s11, 88(sp)
    beqz a0, .Lbad
    beqz a1, .Lbad
    li t6, 16384
    addi t0, a2, -1
    bgeu t0, t6, .Lbad
    li t0, 48
    mul a2, a2, t0
    add a2, a2, a1
    lw a3, 24(a0)
    lw s2, 28(a0)
    or t0, a3, s2
    srli t0, t0, 1
    bnez t0, .Lbad
    lw s0, 16(a0)
    lw s1, 20(a0)
    bgtu s0, t6, .Lbad
    bgtu s1, t6, .Lbad
    slli t0, a3, 2
    xori t1, t0, 4
    add t0, t0, a0
    add t1, t1, a0
    lw a4, 8(t0)
    lw a5, 8(t1)
    bgtu a4, t6, .Lbad
    bgtu a5, t6, .Lbad
    lw a6, 0(t0)
    lw a7, 0(t1)
    slli t2, t6, 1
    add t0, a6, t6
    add t1, a7, t6
    bgtu t0, t2, .Lbad
    bgtu t1, t2, .Lbad
    mv s6, a1
.Lvalidate:
    lw t0, 0(s6)
    lw t1, 4(s6)
    bgtu t0, t1, .Lbad
    addi t0, s6, 4
    addi t1, s6, 32
1:  lw t2, 0(t0)
    bgtu t2, t6, .Lbad
    addi t0, t0, 4
    bltu t0, t1, 1b
    addi s6, s6, 48
    bltu s6, a2, .Lvalidate
    li s3, 0
.Lpass:
    li s4, 0
    li s5, 0
    mv s6, a1
.Lline:
    mv s7, s6
    li s8, 0
    li s9, 0
    li s10, 0
    li s11, 0
.Lscan:
    lw t0, 16(s7)
    lw t1, 20(s7)
    add t0, t0, t1
    lw t2, 4(s7)
    beq s7, s6, 1f
    add t0, t0, s0
    beqz s2, 1f
    add t1, t0, t2
    add t1, t1, s9
    bgtu t1, a4, .Lendline
1:  lw t1, 0(s7)
    add s8, s8, t0
    add s8, s8, t1
    add s9, s9, t0
    add s9, s9, t2
    lw t0, 8(s7)
    add s10, s10, t0
    lw t0, 12(s7)
    lw t1, 24(s7)
    lw t2, 28(s7)
    add t0, t0, t1
    add t0, t0, t2
    bleu t0, s11, 2f
    mv s11, t0
2:  addi s7, s7, 48
    bltu s7, a2, .Lscan
.Lendline:
    bgtu s8, a4, .Lbad
    add t0, s4, s11
    bgtu t0, a5, .Lbad
    add s11, s4, a7
    add s4, t0, s1
    addi s5, s5, 1
    beqz s3, .Ladvance
    /* Remaining pool and denominator both shrink after every share. */
    bltu a4, s9, 1f
    sub s8, a4, s9
    mv s9, s10
    li s10, 4
    j 2f
1:  sub s9, s9, s8
    sub s8, a4, s8
    li s10, 0
2:  mv t0, a6
.Lplace:
    lw t1, 16(s6)
    add t0, t0, t1
    add t1, s6, s10
    lw t1, 0(t1)
    lw t2, 8(s6)
    bnez s10, 1f
    lw t2, 4(s6)
    sub t2, t2, t1
1:  beqz t2, 2f
    mul t3, s8, t2
    divu t3, t3, s9
    sub s8, s8, t3
    sub s9, s9, t2
    add t1, t1, t3
2:  lw t2, 24(s6)
    lw t3, 12(s6)
    add t2, t2, s11
    bnez a3, .Lcolumn
    sw t0, 32(s6)
    sw t2, 36(s6)
    sw t1, 40(s6)
    sw t3, 44(s6)
    j 3f
.Lcolumn:
    sw t2, 32(s6)
    sw t0, 36(s6)
    sw t3, 40(s6)
    sw t1, 44(s6)
3:  lw t2, 20(s6)
    add t0, t0, t1
    add t0, t0, t2
    add t0, t0, s0
    addi s6, s6, 48
    bltu s6, s7, .Lplace
.Ladvance:
    mv s6, s7
    bltu s6, a2, .Lline
    bnez s3, 1f
    li s3, 1
    j .Lpass
1:  mv a0, s5
    j .Ldone
.Lbad:
    li a0, 0
.Ldone:
    ld s0, 0(sp)
    ld s1, 8(sp)
    ld s2, 16(sp)
    ld s3, 24(sp)
    ld s4, 32(sp)
    ld s5, 40(sp)
    ld s6, 48(sp)
    ld s7, 56(sp)
    ld s8, 64(sp)
    ld s9, 72(sp)
    ld s10, 80(sp)
    ld s11, 88(sp)
    addi sp, sp, 96
    ret
endfunc aui_flex
