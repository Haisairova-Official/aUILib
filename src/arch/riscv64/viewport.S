#include "abi.inc"
function aui_viewport
    blez a2, .Lbad
    blez a3, .Lbad
    addi sp, sp, -32
    sd ra, 0(sp)
    sd s0, 8(sp)
    sd s1, 16(sp)
    mv s0, a0
    lw s1, 0(a0)
    lw a4, 4(a0)
    lw a5, 8(a0)
    subw s1, s1, a4
    subw s1, s1, a5
    divuw a2, a2, a3
    bnez a2, 1f
    li a2, 1
1:  call aui_scroll_range
    bgtz s1, 2f
    mv a0, s0
    li a1, 0x7fffffff
    call aui_scroll_by
2:  lw a0, 0(s0)
    lw a1, 4(s0)
    lw a2, 8(s0)
    subw a0, a0, a2
    ble a0, a1, 3f
    mv a0, a1
3:  ld ra, 0(sp)
    ld s0, 8(sp)
    ld s1, 16(sp)
    addi sp, sp, 32
    ret
.Lbad:
    li a0, 0
    ret
endfunc aui_viewport
