#include "../abi.inc"
/* a0 cell, a1 count, a2 query, a3 first, a4 last, a5 capacity, a6 out. */
function aui_text_geometry
    beqz a0, .Lbad
    beqz a2, .Lbad
    blez a1, .Lbad
    lw t0, 0(a2)
    lw a3, 4(a2)
    lw a4, 8(a2)
    li t1, 2
    beq t0, t1, .Lhit
    lw a5, 12(a2)
    ld a6, 16(a2)
    bltz a5, .Lbad
    beqz a5, 1f
    beqz a6, .Lbad
1:  li t1, 1
    beq t0, t1, .Lmeasure
    li t1, 3
    beq t0, t1, .Lcaret
    li t1, 4
    bne t0, t1, .Lbad
    li a7, 0
    beq a3, a4, .Lcount
    blt a3, a4, .Lselection
    mv t0, a3
    mv a3, a4
    mv a4, t0
.Lselection:
    lw t0, 0(a0)
    lw t1, 4(a0)
    beq t0, t1, 1f
    blt t0, t1, 2f
    mv t2, t0
    mv t0, t1
    mv t1, t2
2:  ble t1, a3, 1f
    bge t0, a4, 1f
    bge a7, a5, 3f
    .irp off,0,4,8,12
        lw t0, 8+\off(a0)
        sw t0, \off(a6)
    .endr
    addi a6, a6, 16
3:  addi a7, a7, 1
1:  addi a0, a0, 24
    addi a1, a1, -1
    bnez a1, .Lselection
.Lcount:
    mv a0, a7
    ret
.Lcaret:
    li a7, -1
1:  lw t0, 0(a0)
    lw t1, 4(a0)
    beq t0, a3, 2f
    bne t1, a3, 4f
    lw t2, 16(a0)
    j 3f
2:  li t2, 0
3:  li a7, 1
    beqz a5, .Lcount
    lw t0, 8(a0)
    lw t1, 12(a0)
    addw t0, t0, t2
    lw t2, 20(a0)
    sw t0, 0(a6)
    sw t1, 4(a6)
    sw a7, 8(a6)
    sw t2, 12(a6)
    beqz a4, .Lcount
4:  addi a0, a0, 24
    addi a1, a1, -1
    bnez a1, 1b
    j .Lcount
.Lhit:
    li a7, -1
    li a5, -1
1:  lw t0, 12(a0)
    lw t1, 20(a0)
    subw t0, a4, t0
    bgeu t0, t1, 4f
    lw t0, 8(a0)
    sub t0, t0, a3
    neg t1, t0
    lw t2, 16(a0)
    bgeu t1, t2, 6f
    slli t1, t1, 1
    lw a7, 0(a0)
    ble t1, t2, .Lcount
    lw a7, 4(a0)
    j .Lcount
6:  mv t1, t0
    bgez t1, 2f
    neg t1, t1
2:  bgeu t1, a5, 3f
    mv a5, t1
    lw a7, 0(a0)
3:  lw t1, 16(a0)
    add t0, t0, t1
    bgez t0, 5f
    neg t0, t0
5:  bgeu t0, a5, 4f
    mv a5, t0
    lw a7, 4(a0)
4:  addi a0, a0, 24
    addi a1, a1, -1
    bnez a1, 1b
    j .Lcount
.Lmeasure:
    li a7, 1
    beqz a5, .Lcount
    lw a2, 8(a0)
    lw a3, 12(a0)
    mv a4, a2
    mv a5, a3
1:  lw t0, 8(a0)
    lw t1, 12(a0)
    lw t2, 16(a0)
    lw t3, 20(a0)
    bge t0, a2, 2f
    mv a2, t0
2:  bge t1, a3, 3f
    mv a3, t1
3:  addw t0, t0, t2
    addw t1, t1, t3
    ble t0, a4, 4f
    mv a4, t0
4:  ble t1, a5, 5f
    mv a5, t1
5:  addi a0, a0, 24
    addi a1, a1, -1
    bnez a1, 1b
    subw a4, a4, a2
    subw a5, a5, a3
    sw a2, 0(a6)
    sw a3, 4(a6)
    sw a4, 8(a6)
    sw a5, 12(a6)
    j .Lcount
.Lbad:
    li a0, -1
    ret
endfunc aui_text_geometry
