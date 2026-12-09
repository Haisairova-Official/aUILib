#include "abi.inc"
function aui_progress
    addi sp, sp, -64
    sd ra, 16(sp)
    sd a0, 24(sp)
    sd a1, 32(sp)
    sd a2, 40(sp)
    sd a3, 48(sp)
    lw a2, 12(a1)
    srliw a2, a2, 1
    lw a3, 12(a3)
    call aui_round
    ld a2, 40(sp)
    blez a2, 2f
    ld a0, 24(sp)
    ld a1, 32(sp)
    ld a3, 48(sp)
    lw a4, 8(a1)
    lw a5, 12(a1)
    lw a6, 0(a1)
    lw a7, 4(a1)
    li t0, 1000
    ble a2, t0, 1f
    mv a2, t0
1:  mulw a4, a4, a2
    addiw a4, a4, 999
    divuw a4, a4, t0
    sw a6, 0(sp)
    sw a7, 4(sp)
    sw a4, 8(sp)
    sw a5, 12(sp)
    mv a1, sp
    srliw a2, a5, 1
    lw a3, 0(a3)
    call aui_round
2:  ld ra, 16(sp)
    addi sp, sp, 64
    ret
endfunc aui_progress
