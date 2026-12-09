#include "../abi.inc"
/* a0 ring, a1 live, a2 composition, a3 command, a4 staging, a5 slot,
 * a6 ring index, a7 ring capacity, t0 undo, t1 redo. */
.macro snapshot dst, src
    lw t2,12(\src)
    ld t3,16(\src)
    lw t4,24(\src)
    sw t2,12(\dst)
    sd t3,16(\dst)
    sw t4,24(\dst)
    ld t3,0(\src)
    ld t4,0(\dst)
1:  add t5,t3,t2
    lbu t6,0(t5)
    add t5,t4,t2
    sb t6,0(t5)
    addi t2,t2,-1
    bgez t2,1b
.endm
function aui_history
    beqz a0,.Lbad
    beqz a1,.Lbad
    beqz a2,.Lbad
    ld a5,0(a0)
    beqz a5,.Lbad
    lw a7,8(a0)
    blez a7,.Lbad
    lw a6,12(a0)
    bgeu a6,a7,.Lbad
    lw t0,16(a0)
    lw t1,20(a0)
    bgtu t0,a7,.Lbad
    sub t2,a7,t0
    bgtu t1,t2,.Lbad
    slli a4,a7,5
    add a4,a4,a5
    lw t6,8(a1)
    blez t6,.Lbad
    lw t2,8(a4)
    bne t2,t6,.Lbad
    ld t2,0(a4)
    beqz t2,.Lbad
    ld t3,0(a1)
    beqz t3,.Lbad
    lw t2,12(a1)
    bgeu t2,t6,.Lbad
    add t3,t3,t2
    lbu t3,0(t3)
    bnez t3,.Lbad
    lw t4,16(a2)
    blez t4,.Lbad
    lw t5,28(a0)
    beq t5,t4,1f
    bnez t5,.Lbad
    li t3,1
    bne a3,t3,.Lbad
1:  lw t5,24(a0)
    addi t3,a3,-2
    seqz t3,t3
    bne t5,t3,.Lbad
    li t3,1
    bne a3,t3,.Lchoose
    sw t4,28(a0)
    sw a3,24(a0)
    snapshot a4,a1
    j .Lok
.Lchoose:
    li t3,3
    bne a3,t3,1f
    beqz t0,.Lbad
    bnez a6,2f
    mv a6,a7
2:  addi a6,a6,-1
1:  slli t3,a6,5
    add a5,a5,t3
    lw t3,8(a5)
    bne t3,t6,.Lbad
    ld t3,0(a5)
    beqz t3,.Lbad
    li t4,2
    bne a3,t4,.Lrestore
    sw zero,24(a0)
    lw t3,12(a4)
    bne t2,t3,.Lrecord
    ld t3,0(a4)
    ld t4,0(a1)
1:  lbu t5,0(t3)
    lbu t6,0(t4)
    bne t5,t6,.Lrecord
    addi t3,t3,1
    addi t4,t4,1
    addi t2,t2,-1
    bgez t2,1b
    j .Lbad
.Lrecord:
    li t1,0
    j .Lrotate
.Lrestore:
    li t4,3
    beq a3,t4,1f
    li t4,4
    bne a3,t4,.Lbad
    beqz t1,.Lbad
1:  ld t2,8(a2)
    addi t2,t2,1
    beqz t2,.Lbad
    ld t4,0(a2)
    beqz t4,.Lbad
    lw t5,20(a2)
    blez t5,.Lbad
    lw t5,12(a5)
    bgeu t5,t6,.Lbad
    add t3,t3,t5
    lbu t5,0(t3)
    bnez t5,.Lbad
    sb zero,0(t4)
    sd zero,24(a2)
    sw zero,32(a2)
    sd t2,8(a2)
    snapshot a4,a1
    snapshot a1,a5
.Lrotate:
    .irp off,0,8,16,24
    ld t2,\off(a4)
    ld t3,\off(a5)
    sd t2,\off(a5)
    sd t3,\off(a4)
    .endr
    li t2,3
    bne a3,t2,1f
    addi t0,t0,-1
    addi t1,t1,1
    j .Lnext
1:  li t2,4
    bne a3,t2,2f
    addi t1,t1,-1
2:  beq t0,a7,3f
    addi t0,t0,1
3:  addi a6,a6,1
    bltu a6,a7,.Lnext
    li a6,0
.Lnext:
    sw a6,12(a0)
    sw t0,16(a0)
    sw t1,20(a0)
.Lok:
    li a0,1
    ret
.Lbad:
    li a0,0
    ret
endfunc aui_history
