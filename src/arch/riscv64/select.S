#include "abi.inc"
function aui_select
    beqz a1, .Lcancel
    li a4, -5
    beq a2, a4, .Lcancel
    li a4, -1
    beq a2, a4, .Lopen
    lw a3, 4(a0)
    li a4, -2
    beq a2, a4, .Lnext
    li a4, -3
    beq a2, a4, .Lnext
    li a4, -4
    beq a2, a4, 1f
    mv a3, a2
1:  sltiu a4, a3, 64
    beqz a4, .Lsame
    srl a4, a1, a3
    andi a4, a4, 1
    beqz a4, .Lsame
    lw a4, 0(a0)
    sw a3, 0(a0)
    sw a3, 4(a0)
    sw zero, 8(a0)
    xor a4, a4, a3
    snez a0, a4
    ret
.Lopen:
    lw a3, 0(a0)
    sltiu a4, a3, 64
    beqz a4, 1f
    srl a4, a1, a3
    andi a4, a4, 1
    bnez a4, .Lhighlight
1:  li a3, -1
.Lnext:
    addi sp, sp, -16
    sd a0, 0(sp)
    sd ra, 8(sp)
    mv a0, a1
    mv a1, a3
    addi a2, a2, 3
    seqz a2, a2
    call aui_focus_next
    mv a3, a0
    ld a0, 0(sp)
    ld ra, 8(sp)
    addi sp, sp, 16
.Lhighlight:
    li a4, 1
    sw a3, 4(a0)
    sw a4, 8(a0)
    j .Lsame
.Lcancel:
    lw a3, 0(a0)
    sw a3, 4(a0)
    sw zero, 8(a0)
.Lsame:
    li a0, 0
    ret
endfunc aui_select
