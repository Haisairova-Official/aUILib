#include "abi.inc"
.macro transpose base
    lw t0, 0(\base)
    lw t1, 4(\base)
    lw t2, 8(\base)
    lw t3, 12(\base)
    sw t1, 0(sp)
    sw t0, 4(sp)
    sw t3, 8(sp)
    sw t2, 12(sp)
.endm

function aui_hscroll_pointer
    addi sp, sp, -32
    sd ra, 16(sp)
    transpose a1
    mv a1, sp
    mv a5, a2
    mv a2, a3
    mv a3, a5
    call aui_scroll_pointer
    ld ra, 16(sp)
    addi sp, sp, 32
    ret
endfunc aui_hscroll_pointer

function aui_hscroll_paint
    addi sp, sp, -64
    sd ra, 16(sp)
    sd s0, 24(sp)
    sd s1, 32(sp)
    sd s2, 40(sp)
    sd s3, 48(sp)
    mv s0, a0
    mv s1, a1
    mv s2, a2
    mv s3, a3
    transpose a2
    mv a0, a1
    mv a1, sp
    mv a2, sp
    call aui_scroll_thumb
    lw a2, 12(sp)
    beqz a2, 2f
    transpose sp
    mv a0, s0
    mv a1, s2
    srliw a2, t2, 1
    lw a3, 12(s3)
    call aui_round
    mv a0, s0
    mv a1, sp
    lw a2, 12(s2)
    srliw a2, a2, 1
    lw a4, 12(s1)
    lw a3, 16(s3)
    beqz a4, 1f
    lw a3, 20(s3)
1:  call aui_round
2:  ld ra, 16(sp)
    ld s0, 24(sp)
    ld s1, 32(sp)
    ld s2, 40(sp)
    ld s3, 48(sp)
    addi sp, sp, 64
    ret
endfunc aui_hscroll_paint
