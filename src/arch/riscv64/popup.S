#include "abi.inc"
function aui_popup
    bltz a3, .Lbad
    lw a4, 0(a0)
    lw a5, 4(a0)
    lw a6, 8(a0)
    lw a7, 12(a0)
    lw t0, 8(a2)
    lw t1, 12(a2)
    ble t0, a6, 1f
    mv t0, a6
1:  blez t0, .Lbad
    blez t1, .Lbad
    blez a7, .Lbad
    lw t2, 0(a1)
    lw t3, 4(a1)
    lw t4, 12(a1)
    addw a6, a6, a4
    subw a6, a6, t0
    ble t2, a6, 1f
    mv t2, a6
1:  bge t2, a4, 2f
    mv t2, a4
2:  subw t5, t3, a3
    addw t3, t3, t4
    addw t3, t3, a3
    bge t3, a5, 3f
    mv t3, a5
3:  addw a7, a7, a5
    ble t5, a7, 4f
    mv t5, a7
4:  subw a7, a7, t3
    li a0, 1
    bge a7, t1, .Lstore
    subw a5, t5, a5
    blt a7, a5, .Labove
    mv t1, a7
    j .Lstore
.Labove:
    li a0, -1
    ble t1, a5, 5f
    mv t1, a5
5:  subw t3, t5, t1
.Lstore:
    blez t1, .Lbad
    sw t2, 0(a2)
    sw t3, 4(a2)
    sw t0, 8(a2)
    sw t1, 12(a2)
    ret
.Lbad:
    li a0, 0
    ret
endfunc aui_popup
