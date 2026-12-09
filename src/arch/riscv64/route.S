#include "abi.inc"
/* s0=route, s1=one-before-first node, s2=count, s3=message,
 * s4=candidate ID, s5=event type or Tab direction. */
.macro node out, id
    slli \out, \id, 2
    add \out, \out, \id
    slli \out, \out, 3
    add \out, s1, \out
.endm

function aui_dispatch
    addi sp, sp, -64
    sd s0, 0(sp)
    sd s1, 8(sp)
    sd s2, 16(sp)
    sd s3, 24(sp)
    sd s4, 32(sp)
    sd s5, 40(sp)
    sd s6, 48(sp)
    sd ra, 56(sp)
    mv s0, a0
    addi s1, a1, -40
    mv s2, a2
    mv s3, a3
    blez s2, .Lclear
    lw s5, 0(s3)
    li t0, 7
    beq s5, t0, .Lclear
    li t0, 5
    bgeu s5, t0, .Lkeyboard
    mv s4, s2
.Lscan:
    li a0, 1
    jal .Lvalid
    bnez a0, .Lhit
    addi s4, s4, -1
    bnez s4, .Lscan
.Lhit:
    sw s4, 0(s0)
    li t0, 2
    bne s5, t0, .Lcaptured
    sw s4, 4(s0)
    mv a1, s4
.Lnearest:
    beqz a1, .Lfocus
    node a2, a1
    lw a3, 20(a2)
    andi a3, a3, 4
    bnez a3, .Lfocus
    lw a1, 16(a2)
    j .Lnearest
.Lfocus:
    sw a1, 8(s0)
    j .Ldeliver
.Lcaptured:
    li t0, 4
    beq s5, t0, .Ldeliver
    lw t1, 4(s0)
    beqz t1, .Ldeliver
    mv s4, t1
    li t0, 3
    bne s5, t0, 1f
    sw zero, 4(s0)
1:  li a0, 0
    jal .Lvalid
    bnez a0, .Ldeliver
    sw zero, 4(s0)
    j .Lnone
.Lkeyboard:
    lw s4, 8(s0)
    li t0, 5
    bne s5, t0, .Lkeytarget
    lw a1, 12(s3)
    li s5, 1
    li t0, 9
    beq a1, t0, .Ltab
    li t0, -9
    bne a1, t0, .Lkeytarget
    li s5, -1
.Ltab:
    mv s6, s2
.Lseek:
    addw s4, s4, s5
    bgtz s4, 1f
    mv s4, s2
1:  bleu s4, s2, 2f
    li s4, 1
2:  li a0, 0
    jal .Lvalid
    beqz a0, 3f
    node a1, s4
    lw a1, 20(a1)
    andi a1, a1, 4
    bnez a1, .Ltabfound
3:  addi s6, s6, -1
    bnez s6, .Lseek
    li s4, 0
.Ltabfound:
    sw s4, 8(s0)
    j .Lnone
.Lkeytarget:
    li a0, 0
    jal .Lvalid
    bnez a0, .Ldeliver
    sw zero, 8(s0)
    j .Lnone
.Ldeliver:
    beqz s4, .Lnone
    node s6, s4
    ld t0, 24(s6)
    beqz t0, .Lparent
    ld a0, 32(s6)
    mv a1, s4
    mv a2, s3
    jalr t0
    bnez a0, .Lconsumed
.Lparent:
    lw a1, 16(s6)
    bgeu a1, s4, .Lnone
    mv s4, a1
    j .Ldeliver
.Lclear:
    sw zero, 0(s0)
    sw zero, 4(s0)
    sw zero, 8(s0)
.Lnone:
    li s4, 0
.Lconsumed:
    mv a0, s4
    ld s0, 0(sp)
    ld s1, 8(sp)
    ld s2, 16(sp)
    ld s3, 24(sp)
    ld s4, 32(sp)
    ld s5, 40(sp)
    ld s6, 48(sp)
    ld ra, 56(sp)
    addi sp, sp, 64
    ret

/* a0 selects pointer clipping, with pass-through checked on the target
 * and clipping/disabled checks on every ancestor. */
.Lvalid:
    addi a1, s4, -1
    bgeu a1, s2, .Linvalid
    mv a1, s4
.Lancestor:
    node a2, a1
    lw a3, 20(a2)
    andi t0, a3, 3
    bnez t0, .Linvalid
    beqz a0, .Lascend
    bne a1, s4, 1f
    andi t0, a3, 8
    bnez t0, .Linvalid
1:  lw t0, 4(s3)
    lw t1, 0(a2)
    subw t0, t0, t1
    lw t1, 8(a2)
    bgeu t0, t1, .Linvalid
    lw t0, 8(s3)
    lw t1, 4(a2)
    subw t0, t0, t1
    lw t1, 12(a2)
    bgeu t0, t1, .Linvalid
.Lascend:
    lw a3, 16(a2)
    bgeu a3, a1, .Linvalid
    mv a1, a3
    bnez a1, .Lancestor
    li a0, 1
    ret
.Linvalid:
    li a0, 0
    ret
endfunc aui_dispatch
