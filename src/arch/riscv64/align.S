#include "abi.inc"
function aui_align
    or t0, a2, a3
    li t1, 3
    bgtu t0, t1, .Lbad
    lw t2, 8(a0)
    lw t3, 12(a0)
    lw t4, 8(a1)
    lw t5, 12(a1)
    li t0, 16384
    bgtu t2, t0, .Lbad
    bgtu t3, t0, .Lbad
    bgtu t4, t0, .Lbad
    bgtu t5, t0, .Lbad
    lw a4, 0(a0)
    lw a5, 4(a0)
    beq a2, t1, 1f
    blt t4, t2, 2f
1:  mv t4, t2
2:  beq a3, t1, 3f
    blt t5, t3, 4f
3:  mv t5, t3
4:  sub t2, t2, t4
    sub t3, t3, t5
    mul t2, t2, a2
    mul t3, t3, a3
    srli t2, t2, 1
    srli t3, t3, 1
    add a4, a4, t2
    add a5, a5, t3
    sw a4, 0(a1)
    sw a5, 4(a1)
    sw t4, 8(a1)
    sw t5, 12(a1)
    li a0, 1
    ret
.Lbad:
    li a0, 0
    ret
endfunc aui_align
