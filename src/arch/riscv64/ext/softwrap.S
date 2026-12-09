#include "../abi.inc"
/* Validate first. The scanner may rewind up to the last usable boundary.
 * No cell is scanned more than twice, even for unbreakable long runs. */
function aui_soft_wrap
    beqz a3, .Lbad
    lw a4, 0(a3)
    lw a5, 4(a3)
    li t0, 16384
    addi t1, a4, -1
    bgeu t1, t0, .Lbad
    addi t1, a5, -1
    bgeu t1, t0, .Lbad
    bltz a1, .Lbad
    beqz a1, .Lzero
    beqz a0, .Lbad
    mul t1, a1, a5
    srli t1, t1, 31
    bnez t1, .Lbad
    mv t1, a0
    mv t2, a2
    mv t3, a1
    li t4, 2
1:  lw t5, 16(t1)
    bgtu t5, t0, .Lbad
    beqz a2, 2f
    lw t5, 0(t2)
    bgtu t5, t4, .Lbad
    addi t2, t2, 4
2:  addi t1, t1, 24
    addi t3, t3, -1
    bnez t3, 1b
    li a3, 0                     /* next unplaced index */
    li a6, 0                     /* lines */
    li a7, 0                     /* y */
.Lline:
    mv t0, a0
    mv t1, a3
    mv t2, a3                    /* last legal break */
    li t3, 0
.Lscan:
    lw t5, 16(t0)
    add t3, t3, t5
    bgt t3, a4, .Loverflow
    addi t0, t0, 24
    addi t1, t1, 1
    beq t1, a1, .Lplace
    beqz a2, .Lscan
    slli t5, t1, 2
    add t5, t5, a2
    lw t5, -4(t5)
    beq t5, t4, .Lplace
    beqz t5, .Lscan
    mv t2, t1
    j .Lscan
.Loverflow:
    bne t1, a3, 1f
    addi t1, t1, 1               /* still advance on an oversized cell */
    j .Lplace
1:  beq t2, a3, .Lplace
    mv t1, t2
.Lplace:
    li t3, 0
1:  sw t3, 8(a0)
    sw a7, 12(a0)
    sw a5, 20(a0)
    lw t5, 16(a0)
    add t3, t3, t5
    addi a0, a0, 24
    addi a3, a3, 1
    blt a3, t1, 1b
    add a7, a7, a5
    addi a6, a6, 1
    blt a3, a1, .Lline
    mv a0, a6
    ret
.Lzero:
    li a0, 0
    ret
.Lbad:
    li a0, -1
    ret
endfunc aui_soft_wrap
