#include "abi.inc"
#if !defined(AUI_SELECT) || defined(AUI_USE_BOX)
function aui_box
    li a3, 16384
    addiw t0, a2, -1
    bgeu t0, a3, .Lbad
    lw a4, 16(a0)
    lw a5, 20(a0)
    bgtu a4, a3, .Lbad
    sltiu t1, a5, 2
    beqz t1, .Lbad
    slli a5, a5, 2
    add t1, a0, a5
    lw a6, 8(t1)
    bgtu a6, a3, .Lbad
    mul t0, t0, a4
    sub a6, a6, t0
    bltz a6, .Lbad
    /* Measure before changing any rectangle. */
    li a7, 0
    mv t0, a1
    mv t2, a2
.Lmeasure:
    lw t3, 0(t0)
    lw t4, 4(t0)
    bgtu t3, a6, .Lbad
    bgtu t4, a3, .Lbad
    sub a6, a6, t3
    add a7, a7, t4
    addi t0, t0, 24
    addi t2, t2, -1
    bnez t2, .Lmeasure
    lw t1, 0(t1)
    add a5, a5, a1
    lw t3, 0(a0)
    lw t4, 4(a0)
    lw t5, 8(a0)
    lw t6, 12(a0)
.Lplace:
    sw t3, 8(a1)
    sw t4, 12(a1)
    sw t5, 16(a1)
    sw t6, 20(a1)
    sw t1, 8(a5)
    lw t0, 0(a1)
    lw t2, 4(a1)
    beqz t2, 1f
    mul a3, t2, a6
    divu a3, a3, a7
    sub a7, a7, t2
    sub a6, a6, a3
    add t0, t0, a3
1:  sw t0, 16(a5)
    add t1, t1, t0
    add t1, t1, a4
    addi a5, a5, 24
    addi a1, a1, 24
    addi a2, a2, -1
    bnez a2, .Lplace
    li a0, 1
    ret
.Lbad:
    li a0, 0
    ret
endfunc aui_box
#endif

#if !defined(AUI_SELECT) || defined(AUI_USE_GRID)
.macro cell origin,extent,count,index
    add \extent, \extent, a5
    divu t4, \extent, \count
    remu t5, \extent, \count
    bltu t4, a5, .Linvalid
    mul t6, t4, \index
    add \origin, \origin, t6
    sub \extent, t4, a5
    bgeu \index, t5, 1f
    mv t5, \index
    addi \extent, \extent, 1
1:  add \origin, \origin, t5
.endm
function aui_grid_cell
    lw a3, 16(a0)
    lw a4, 20(a0)
    lw a5, 24(a0)
    li a6, 16384
    addiw t0, a3, -1
    addiw t1, a4, -1
    bgeu t0, a6, .Linvalid
    bgeu t1, a6, .Linvalid
    bgtu a5, a6, .Linvalid
    divuw a7, a1, a3
    bgeu a7, a4, .Linvalid
    remuw a1, a1, a3
    lw t0, 0(a0)
    lw t1, 4(a0)
    lw t2, 8(a0)
    lw t3, 12(a0)
    bgtu t2, a6, .Linvalid
    bgtu t3, a6, .Linvalid
    cell t0, t2, a3, a1
    cell t1, t3, a4, a7
    sw t0, 0(a2)
    sw t1, 4(a2)
    sw t2, 8(a2)
    sw t3, 12(a2)
    li a0, 1
    ret
.Linvalid:
    li a0, 0
    ret
endfunc aui_grid_cell
#endif
