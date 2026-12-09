#include "../abi.inc"

#if !defined(AUI_SELECT) || defined(AUI_USE_ACTIONS)
function aui_action_match
    beqz a0, .Lnomatch
    sw zero, 20(a0)
    lw a3, 8(a0)
    lw a4, 0(a0)
    li t0, 2
    bne a3, t0, 1f
    sw zero, 16(a0)
    li t1, 1
    bne a4, t1, .Lnomatch
    j 2f
1:  li t1, 1
    bne a3, t1, .Lnomatch
2:  addi t1, a4, -1
    bgtu t1, t0, .Lnomatch
    beqz a1, .Lnomatch
    blez a2, .Lnomatch
    lw a5, 4(a0)
    lw a6, 12(a0)
.Lmatch:
    lw t1, 0(a1)
    bne t1, a4, .Lnext
    lw t1, 4(a1)
    bne t1, a5, .Lnext
    lw t1, 8(a1)
    bne t1, a6, .Lnext
    lw t1, 16(a1)
    andi t2, t1, 2
    bnez t2, .Lnomatch
    bne a3, t0, 3f
    andi t2, t1, 1
    beqz t2, .Lnomatch
3:  lw t1, 12(a1)
    blez t1, .Lnomatch
    sw t1, 20(a0)
    mv a0, t1
    ret
.Lnext:
    addi a1, a1, 20
    addi a2, a2, -1
    bnez a2, .Lmatch
.Lnomatch:
    li a0, 0
    ret
endfunc aui_action_match
#endif

#if !defined(AUI_SELECT) || defined(AUI_USE_FOCUSROUTE)
function aui_focus_route
    beqz a0, .Lreturn
    addi sp, sp, -96
    sd ra, 88(sp)
    sd s0, 80(sp)
    sd s1, 72(sp)
    sd s2, 64(sp)
    sd s3, 56(sp)
    sd s4, 48(sp)
    sd s5, 40(sp)
    sd s6, 32(sp)
    mv s0, a0
    mv s1, a1
    mv s2, a2
    mv s3, a3
    beqz s1, .Lclear
    blez s2, .Lclear
    beqz s3, .Lclear
    lw s4, 24(s3)
    bgtu s4, s2, .Lclear
    lw s5, 0(s3)
    li t0, 6
    beq s5, t0, .Lclear
    li t0, 5
    bne s5, t0, 1f
    sw zero, 0(s0)
    sw zero, 4(s0)
    j .Lfocus
1:  lw a0, 0(s0)
    jal ra, .Lvalid
    sw a0, 0(s0)
    lw a0, 4(s0)
    jal ra, .Lvalid
    sw a0, 4(s0)
.Lfocus:
    lw a0, 8(s0)
    li t0, 4
    bne s5, t0, 2f
    lw a0, 4(s3)
2:  jal ra, .Lvalid
    beqz a0, 3f
    li t0, 40
    mul t0, t0, a0
    add t0, s1, t0
    lw t0, -20(t0)
    andi t0, t0, 4
    bnez t0, 3f
    li a0, 0
3:  sw a0, 8(s0)
    li t0, 1
    bne s5, t0, .Ldone
    lw t1, 8(s3)
    bne t1, t0, .Ldone
    lw t1, 20(s3)
    bnez t1, .Ldone
    lw t1, 12(s3)
    bgtu t1, t0, .Ldone
    lw t2, 4(s3)
    li t3, -9
    beq t2, t3, .Ltab
    li t3, 9
    bne t2, t3, .Ldone
    beqz t1, .Ltab
    neg t2, t2
.Ltab:
    li t0, 5
    sd t0, 0(sp)
    sw zero, 8(sp)
    sw t2, 12(sp)
    sd zero, 16(sp)
    li s6, 0
.Lstep:
    mv a0, s0
    mv a1, s1
    mv a2, s2
    mv a3, sp
    call aui_dispatch
    lw a0, 8(s0)
    beq a0, s6, .Lempty
    bnez s6, 1f
    mv s6, a0
1:  jal ra, .Lvalid
    beqz a0, .Lstep
    j .Ldone
.Lclear:
    sw zero, 0(s0)
    sw zero, 4(s0)
.Lempty:
    sw zero, 8(s0)
    li a0, 0
.Ldone:
    ld ra, 88(sp)
    ld s0, 80(sp)
    ld s1, 72(sp)
    ld s2, 64(sp)
    ld s3, 56(sp)
    ld s4, 48(sp)
    ld s5, 40(sp)
    ld s6, 32(sp)
    addi sp, sp, 96
.Lreturn:
    ret

/* Only strictly earlier parents may be followed. Visit the entire chain
 * even when the requested subtree root has already been reached. */
.Lvalid:
    addi t0, a0, -1
    bgeu t0, s2, .Linvalid
    mv t0, a0
    mv t1, s4
.Lancestor:
    bne t0, s4, 1f
    li t1, 0
1:  li t2, 40
    mul t2, t2, t0
    add t2, s1, t2
    lw t3, -20(t2)
    andi t3, t3, 3
    bnez t3, .Linvalid
    lw t2, -24(t2)
    bgeu t2, t0, .Linvalid
    mv t0, t2
    bnez t0, .Lancestor
    beqz t1, .Lreturn
.Linvalid:
    li a0, 0
    ret
endfunc aui_focus_route
#endif
