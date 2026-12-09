/* Box filter with replicated borders. Four unsigned channel sums fit
 * in the scalar register t5, in order B,R,G,A from least to most significant. */
#include "abi.inc"
.macro expand addr
    lwu t6, 0(\addr)
    slli s4, t6, 24
    or t6, t6, s4
    and t6, t6, s0
.endm
function aui_blur
    beqz a0, .Lreturn
    beqz a1, .Lreturn
    beq a0, a1, .Lreturn
    addi t0, a2, -1
    addi t1, a3, -1
    or t0, t0, t1
    srli t0, t0, 14
    bnez t0, .Lreturn
    blez a4, .Lreturn
    li t0, 64
    ble a4, t0, 1f
    mv a4, t0
1:  addi sp, sp, -48
    sd s0, 0(sp)
    sd s1, 8(sp)
    sd s2, 16(sp)
    sd s3, 24(sp)
    sd s4, 32(sp)
    li s0, 0x00ff00ff00ff00ff
    slli a5, a2, 2
    li a6, 4
    slli a7, a4, 1
    addi a7, a7, 1
    li s1, 2
.Lpass:
    mv t0, a3
.Lline:
    addi t1, a2, -1
    mul t1, t1, a6
    add t1, t1, a0                 /* last pixel */
    mv t2, a0
    mul t3, a4, a6
    sub t3, a0, t3                 /* outgoing, possibly before the buffer */
    mv t4, a1
    expand a0
    mul t5, t6, a4
    add t5, t5, t6
    mv s2, a4
.Lseed:
    beq t2, t1, 1f
    add t2, t2, a6
1:  expand t2
    add t5, t5, t6
    addi s2, s2, -1
    bnez s2, .Lseed
    mv s2, a2
.Lpixel:
    slli s3, t5, 48
    srli s3, s3, 48
    divu s3, s3, a7
    srli t6, t5, 48
    divu t6, t6, a7
    slli t6, t6, 24
    or s3, s3, t6
    .irp bit,16,32
        slli t6, t5, (48-\bit)
        srli t6, t6, 48
        divu t6, t6, a7
        slli t6, t6, (\bit % 24)
        or s3, s3, t6
    .endr
    sw s3, 0(t4)
    addi s2, s2, -1
    beqz s2, .Lnext
    add t4, t4, a6
    mv s3, t3
    bge t3, a0, 1f
    mv s3, a0
1:  add t3, t3, a6
    expand s3
    sub t5, t5, t6
    beq t2, t1, 2f
    add t2, t2, a6
2:  expand t2
    add t5, t5, t6
    j .Lpixel
.Lnext:
    add a0, a0, a5
    add a1, a1, a5
    addi t0, t0, -1
    bnez t0, .Lline
    addi s1, s1, -1
    beqz s1, .Ldone
    mul t0, a5, a3
    sub t1, a1, t0
    sub a1, a0, t0
    mv a0, t1
    mv t0, a2
    mv a2, a3
    mv a3, t0
    mv t0, a5
    mv a5, a6
    mv a6, t0
    j .Lpass
.Ldone:
    ld s0, 0(sp)
    ld s1, 8(sp)
    ld s2, 16(sp)
    ld s3, 24(sp)
    ld s4, 32(sp)
    addi sp, sp, 48
.Lreturn:
    ret
endfunc aui_blur
