#include "../abi.inc"
/* Use signed RV64 sums throughout clipping. Boxes are half-open, 4-byte
 * aligned. No packed loads or optional vector/min/max instructions. */
.macro clip offset, bound, lo, hi
    lw \lo, \offset(a4)
    lw \hi, \offset+8(a4)
    blez \hi, .Ltake
    bge \lo, \bound, .Ltake
    add \hi, \hi, \lo
    blez \hi, .Ltake
    bgez \lo, 1f
    li \lo, 0
1:  ble \hi, \bound, 2f
    mv \hi, \bound
2:
.endm
.macro accumulate offset, edge, skip
    lw t4, \offset(a7)
    \skip t4, \edge, 1f
    sw \edge, \offset(a7)
1:
.endm
function aui_damage
    beqz a0, .Lbad
    beqz a5, .Lbad
    li t0, 1
    bgtu a1, t0, .Lbad
    li t0, 16384
    addi t1, a2, -1
    bgeu t1, t0, .Lbad
    addi t1, a3, -1
    bgeu t1, t0, .Lbad
    addi a7, a0, 8
    slli a6, a1, 4
    add a6, a7, a6
    beqz a4, .Lfull
    lw t0, 0(a0)
    lw t1, 4(a0)
    bne t0, a2, .Lfull
    bne t1, a3, .Lfull
    clip 0, a2, t0, t2
    clip 4, a3, t1, t3
    li a1, 2
.Lmerge:
    accumulate 0, t0, ble
    accumulate 4, t1, ble
    accumulate 8, t2, bge
    accumulate 12, t3, bge
    addi a7, a7, 16
    addi a1, a1, -1
    bnez a1, .Lmerge
    j .Ltake
.Lfull:
    sw a2, 0(a0)
    sw a3, 4(a0)
    sw zero, 0(a7)
    sw zero, 4(a7)
    sw a2, 8(a7)
    sw a3, 12(a7)
    sw zero, 16(a7)
    sw zero, 20(a7)
    sw a2, 24(a7)
    sw a3, 28(a7)
.Ltake:
    lw t0, 0(a6)
    lw t1, 4(a6)
    lw t2, 8(a6)
    lw t3, 12(a6)
    sw a2, 0(a6)
    sw a3, 4(a6)
    sw zero, 8(a6)
    sw zero, 12(a6)
    snez a0, t2
    bnez t2, 1f
    li t0, 0
    li t1, 0
1:  sub t2, t2, t0
    sub t3, t3, t1
    sw t0, 0(a5)
    sw t1, 4(a5)
    sw t2, 8(a5)
    sw t3, 12(a5)
    ret
.Lbad:
    li a0, -1
    ret
endfunc aui_damage
