/* RV64GC. The straight edges use only integer operations. Evaluate sqrt
 * only within the one-pixel ring between the two circle thresholds. */
#include "abi.inc"
function aui_round
    beqz a0, .Lreturn
    beqz a1, .Lreturn
    lw a4, 8(a1)
    lw a5, 12(a1)
    blez a4, .Lreturn
    blez a5, .Lreturn
    lw a7, 8(a0)
    lw t1, 12(a0)
    blez a7, .Lreturn
    blez t1, .Lreturn
    lw t2, 16(a0)
    blt t2, a7, .Lreturn
    ld a0, 0(a0)
    beqz a0, .Lreturn
    lw t3, 0(a1)
    lw t4, 4(a1)
    sub a7, a7, t3
    sub t1, t1, t4
    ble a7, a4, 1f
    mv a7, a4
1:  ble t1, a5, 2f
    mv t1, a5
2:  neg a6, t3
    bgez a6, 3f
    li a6, 0
3:  neg t0, t4
    bgez t0, 4f
    li t0, 0
4:  bge a6, a7, .Lreturn
    bge t0, t1, .Lreturn
    slli t3, t3, 2
    add a0, a0, t3
    slli a1, t2, 2
    add t4, t4, t0
    mul t4, t4, a1
    add a0, a0, t4
    srliw t2, a3, 24
    beqz t2, .Lreturn
    addi sp, sp, -48
    sd s0, 0(sp)
    sd s1, 8(sp)
    sd s2, 16(sp)
    sd s3, 24(sp)
    sd s4, 32(sp)
    sd s5, 40(sp)
    mv s0, t2                      /* incoming alpha */
    mv t3, a4
    ble a4, a5, 5f
    mv t3, a5
5:  srli t3, t3, 1
    ble a2, t3, 6f
    mv a2, t3
6:  bgez a2, 7f
    li a2, 0
7:  slli a2, a2, 1
    addi s1, a2, -1
    mul s1, s1, s1                 /* squared inner diameter */
    slli s2, a2, 2
    add s2, s2, s1                 /* squared outer diameter */
    li t3, 0x3fe
    slli t3, t3, 52
    fmv.d.x ft1, t3
    addi t3, a2, 1
    fcvt.d.w ft2, t3
    fcvt.d.w ft3, s0
    fmul.d ft3, ft3, ft1
    li s3, 0x00ff00ff00ff00ff
    li s4, 0x0080008000800080
    li t3, 0xff000000
    or a3, a3, t3
    slli a3, a3, 32
    srli a3, a3, 32
    slli t3, a3, 24
    or a3, a3, t3
    and a3, a3, s3
.Lrow:
    sub t3, a5, t0
    addi t3, t3, -1
    ble t3, t0, 1f
    mv t3, t0
1:  slli t3, t3, 1
    sub t3, a2, t3
    addi t3, t3, -1
    bgez t3, 2f
    li t3, 0
2:  mul s5, t3, t3                 /* dy^2 */
    mv t2, a6
.Lpixel:
    mv t3, s0
    beqz s5, .Lpaint
    sub t4, a4, t2
    addi t4, t4, -1
    ble t4, t2, 1f
    mv t4, t2
1:  slli t4, t4, 1
    sub t4, a2, t4
    addi t4, t4, -1
    blez t4, .Lpaint
    mul t4, t4, t4
    add t4, t4, s5
    ble t4, s1, .Lpaint
    bge t4, s2, .Lnext
    fcvt.d.w ft0, t4
    fsqrt.d ft0, ft0
    fsub.d ft0, ft2, ft0
    fmul.d ft0, ft0, ft3
    fadd.d ft0, ft0, ft1
    fcvt.w.d t3, ft0, rtz
    beqz t3, .Lnext
.Lpaint:
    slli t4, t2, 2
    add t4, a0, t4
    li t6, 255
    mv t5, a3
    beq t3, t6, .Lpack
    lwu t5, 0(t4)
    slli t6, t5, 24
    or t5, t5, t6
    and t5, t5, s3
    xori t6, t3, 255
    mul t5, t5, t6
    mul t6, a3, t3
    add t5, t5, t6
    add t5, t5, s4
    srli t6, t5, 8
    and t6, t6, s3
    add t5, t5, t6
    srli t5, t5, 8
    and t5, t5, s3
.Lpack:
    srli t6, t5, 24
    or t5, t5, t6
    sw t5, 0(t4)
.Lnext:
    addi t2, t2, 1
    blt t2, a7, .Lpixel
    add a0, a0, a1
    addi t0, t0, 1
    blt t0, t1, .Lrow
    ld s0, 0(sp)
    ld s1, 8(sp)
    ld s2, 16(sp)
    ld s3, 24(sp)
    ld s4, 32(sp)
    ld s5, 40(sp)
    addi sp, sp, 48
.Lreturn:
    ret
endfunc aui_round
