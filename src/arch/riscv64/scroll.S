#include "abi.inc"
function aui_scroll_range
    bgez a1, 1f
    li a1, 0
1:  bgez a2, 2f
    li a2, 0
2:  sw a1, 0(a0)
    sw a2, 4(a0)
    bgt a1, a2, 3f
    sw zero, 12(a0)
3:  li a1, 0
    tail aui_scroll_by
endfunc aui_scroll_range

function aui_scroll_by
    lwu a2, 8(a0)
    lw a3, 0(a0)
    lwu a4, 4(a0)
    add a2, a2, a1
    sub a3, a3, a4
    ble a2, a3, 1f
    mv a2, a3
1:  bgez a2, 2f
    li a2, 0
2:  sw a2, 8(a0)
    ret
endfunc aui_scroll_by

function aui_scroll_thumb
    lw a3, 0(a1)
    lw a4, 4(a1)
    lw a5, 8(a1)
    lw a6, 12(a1)
    lw t0, 0(a0)
    lw t1, 4(a0)
    li a7, 0
    bge t1, t0, .Lpublish
    blez a6, .Lpublish
    mul a7, t1, a6
    divu a7, a7, t0
    li t2, 16
    bgeu a7, t2, 1f
    mv a7, t2
1:  bleu a7, a6, 2f
    mv a7, a6
2:  sub a6, a6, a7
    lwu t2, 8(a0)
    mul a6, a6, t2
    sub t0, t0, t1
    divu a6, a6, t0
    add a4, a4, a6
.Lpublish:
    sw a3, 0(a2)
    sw a4, 4(a2)
    sw a5, 8(a2)
    sw a7, 12(a2)
    ret
endfunc aui_scroll_thumb

function aui_scroll_pointer
    bnez a4, .Ldown
    lw a1, 12(a0)
    sw zero, 12(a0)
    mv a0, a1
    ret
.Ldown:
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
    mv a2, sp
    call aui_scroll_thumb
    lw a5, 12(sp)
    beqz a5, .Lmiss
    lw a4, 12(s0)
    beqz a4, .Lpress
    li a3, 1
    bne a4, a3, .Lhandled
    lw a4, 12(s1)
    subw a4, a4, a5
    blez a4, .Lhandled
    /* Preserve a 64-bit signed distance when the pointer is off screen. */
    lw a2, 16(s0)
    lw a3, 4(s1)
    sub a1, s3, a2
    sub a1, a1, a3
    bgez a1, 1f
    li a1, 0
1:  ble a1, a4, 2f
    mv a1, a4
2:  lw a2, 0(s0)
    lw a3, 4(s0)
    sub a2, a2, a3
    mul a1, a1, a2
    divu a1, a1, a4
    sw a1, 8(s0)
    j .Lhandled
.Lpress:
    lw a1, 0(s1)
    lw a2, 8(s1)
    subw a1, s2, a1
    bgeu a1, a2, .Lmiss
    lw a1, 4(s1)
    lw a2, 12(s1)
    subw a1, s3, a1
    bgeu a1, a2, .Lmiss
    lw a2, 4(sp)
    subw a2, s3, a2
    bgeu a2, a5, .Lpage
    li a3, 1
    sw a3, 12(s0)
    sw a2, 16(s0)
    j .Lhandled
.Lpage:
    li a3, 2
    sw a3, 12(s0)
    mv a0, s0
    lw a1, 4(s0)
    bgez a2, 1f
    negw a1, a1
1:  call aui_scroll_by
.Lhandled:
    li a0, 1
    j .Ldone
.Lmiss:
    li a0, 0
.Ldone:
    ld ra, 16(sp)
    ld s0, 24(sp)
    ld s1, 32(sp)
    ld s2, 40(sp)
    ld s3, 48(sp)
    addi sp, sp, 64
    ret
endfunc aui_scroll_pointer

#if !defined(AUI_SELECT) || defined(AUI_USE_SCROLLPAINT)
function aui_scroll_paint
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
    mv a0, a1
    mv a1, a2
    mv a2, sp
    call aui_scroll_thumb
    lw a2, 12(sp)
    beqz a2, 2f
    mv a0, s0
    mv a1, s2
    lw a2, 8(s2)
    srliw a2, a2, 1
    lw a3, 12(s3)
    call aui_round
    mv a0, s0
    mv a1, sp
    lw a2, 8(s2)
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
endfunc aui_scroll_paint
#endif
