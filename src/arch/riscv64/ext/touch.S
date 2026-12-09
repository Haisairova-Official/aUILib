#include "../abi.inc"

#if !defined(AUI_SELECT) || defined(AUI_USE_TOUCH)
function aui_touch
    beqz a3, .Linvalid
    beqz a0, .Linvalid
    beqz a2, .Linvalid
    addiw a4, a1, -1
    srli a4, a4, 12
    bnez a4, .Linvalid
    lw a4, 0(a2)
    addiw t2, a4, -1
    sltiu t2, t2, 5
    beqz t2, .Linvalid
    lw a5, 4(a2)
    lw a6, 8(a2)
    lw a7, 12(a2)
    lw t0, 16(a2)
    lw t1, 20(a2)
    li t2, 4
    bge a4, t2, .Lprepare
    li t2, 0x40000000
    addw t3, a6, t2
    addw t4, a7, t2
    or t3, t3, t4
    or t3, t3, t1
    bltz t3, .Linvalid
.Lprepare:
    sw a5, 4(a3)
    sw a6, 8(a3)
    sw a7, 12(a3)
    sw zero, 16(a3)
    sw zero, 20(a3)
    sw t0, 24(a3)
    sw zero, 28(a3)
    li t2, 5
    beq a4, t2, .Lreset
    li t2, 0
.Lscan:
    lw t3, 0(a0)
    bnez t3, 1f
    mv t2, a0
    j 2f
1:  lw t4, 4(a0)
    beq t4, a5, .Lfound
2:  addi a0, a0, 32
    addi a1, a1, -1
    bnez a1, .Lscan
    li t4, 1
    bne a4, t4, .Lnone
    beqz t2, .Linvalid
    sw a4, 0(t2)
    sw a5, 4(t2)
    sw a6, 8(t2)
    sw a7, 12(t2)
    sw a6, 16(t2)
    sw a7, 20(t2)
    sw t0, 24(t2)
    sw t0, 28(t2)
    j .Lemit
.Lfound:
    li t4, 1
    beq a4, t4, .Lnone
    li t4, 4
    beq a4, t4, .Lrelease
    lw t4, 28(a0)
    subw t4, t0, t4
    bltz t4, .Lnone
    sw t4, 28(a3)
    li t4, 3
    beq t3, t4, .Lheld
    li t4, 2
    beq t3, t4, .Ldrag
    lw t4, 8(a0)
    lw t5, 12(a0)
    subw t4, a6, t4
    subw t5, a7, t5
    addw t4, t4, t1
    addw t5, t5, t1
    slliw t1, t1, 1
    bgtu t4, t1, .Ldrag
    bgtu t5, t1, .Ldrag
    li t4, 3
    beq a4, t4, .Ltap
    li a4, 0
    j .Lupdate
.Ldrag:
    lw t4, 16(a0)
    lw t5, 20(a0)
    subw t4, a6, t4
    subw t5, a7, t5
    sw t4, 16(a3)
    sw t5, 20(a3)
    li t4, 3
    beq a4, t4, .Lenddrag
    li t4, 2
    sw t4, 0(a0)
    li a4, 7
.Lupdate:
    sw a6, 16(a0)
    sw a7, 20(a0)
    sw t0, 28(a0)
    j .Lemit
.Lheld:
    li t4, 3
    bne a4, t4, .Lnone
.Lenddrag:
    li a4, 9
    j .Lrelease
.Ltap:
    li a4, 8
.Lrelease:
    sw zero, 0(a0)
    j .Lemit
.Lreset:
    sw zero, 0(a0)
    addi a0, a0, 32
    addi a1, a1, -1
    bnez a1, .Lreset
    j .Lemit
.Linvalid:
    li a4, -1
    beqz a3, .Lexit
    j .Lemit
.Lnone:
    li a4, 0
.Lemit:
    sw a4, 0(a3)
.Lexit:
    mv a0, a4
    ret
endfunc aui_touch
#endif

#if !defined(AUI_SELECT) || defined(AUI_USE_GESTURESCROLL)
function aui_gesture_scroll
    beqz a0, 3f
    beqz a1, 3f
    lw a3, 0(a1)
    li a4, 7
    beq a3, a4, 1f
    li a4, 9
    bne a3, a4, 3f
1:  bnez a2, 2f
    addi a1, a1, 4
2:  lw a1, 16(a1)
    negw a1, a1
    lw a4, 8(a0)
    addi sp, sp, -32
    sd ra, 0(sp)
    sd a0, 8(sp)
    sw a4, 16(sp)
    call aui_scroll_by
    ld ra, 0(sp)
    ld a0, 8(sp)
    lw a4, 16(sp)
    addi sp, sp, 32
    lw a3, 8(a0)
    xor a3, a3, a4
    snez a0, a3
    ret
3:  li a0, 0
    ret
endfunc aui_gesture_scroll
#endif

#if !defined(AUI_SELECT) || defined(AUI_USE_LONGPRESS)
function aui_long_press
    beqz a0, 3f
    beqz a2, 3f
    addiw a4, a1, -1
    srli a4, a4, 12
    bnez a4, 3f
    bltz a3, 3f
    lw a4, 0(a2)
    li a5, 6
    bne a4, a5, 3f
    lw a5, 4(a2)
    li a4, 1
1:  lw a6, 0(a0)
    bne a6, a4, 2f
    lw a7, 4(a0)
    beq a7, a5, .Ltimer
2:  addi a0, a0, 32
    addi a1, a1, -1
    bnez a1, 1b
3:  li a0, 0
    ret
.Ltimer:
    lw a4, 16(a2)
    lw a5, 24(a0)
    lw a6, 28(a0)
    subw a6, a4, a6
    bltz a6, 3b
    subw a5, a4, a5
    bltu a5, a3, 3b
    li a5, 3
    sw a4, 28(a0)
    sw a5, 0(a0)
    li a0, 10
    ret
endfunc aui_long_press
#endif

#if !defined(AUI_SELECT) || defined(AUI_USE_INERTIA)
function aui_inertia
    beqz a0, .Lzero
    beqz a1, .Ltick
    lw a4, 0(a1)
    lw a5, 4(a1)
    li a6, 5
    beq a4, a6, .Lstop
    li a6, 1
    beq a4, a6, .Lstart
    lw a7, 4(a0)
    bne a7, a5, .Lzero
    li a7, 4
    beq a4, a7, .Lstop
    lw a7, 0(a0)
    bne a7, a6, .Lzero
    li a7, 8
    beq a4, a7, .Lstop
    li a7, 7
    beq a4, a7, .Lsample
    li a7, 9
    bne a4, a7, .Lzero
.Lsample:
    lw a6, 28(a1)
    li a7, 0
    li t0, 100
    bgtu a6, t0, .Lsave
    lw t0, 20(a1)
    beqz a3, 1f
    lw t0, 16(a1)
1:  bnez t0, .Lspeed
    li t0, 9
    bne a4, t0, .Lsave
    lw a7, 8(a0)
    j .Lsave
.Lspeed:
    bnez a6, 1f
    li a6, 1
1:  li a7, -1000
    mul a7, t0, a7
    div a7, a7, a6
    li t0, -8192
    bge a7, t0, 2f
    mv a7, t0
2:  li t0, 8192
    ble a7, t0, .Lsave
    mv a7, t0
.Lsave:
    sw a7, 8(a0)
    li t0, 9
    bne a4, t0, .Lzero
    beqz a7, .Lstop
    li a6, 2
    sw a6, 0(a0)
    lw a6, 24(a1)
    sw a6, 16(a0)
    j .Lzero
.Lstart:
    sw a4, 0(a0)
    sw a5, 4(a0)
    sw zero, 8(a0)
    sw zero, 12(a0)
    sw zero, 16(a0)
    j .Lzero
.Ltick:
    lw a4, 0(a0)
    li a5, 2
    bne a4, a5, .Lzero
    lw a4, 16(a0)
    subw a4, a2, a4
    blez a4, .Lzero
    li a5, 250
    bgtu a4, a5, .Lstop
    sw a2, 16(a0)
    lw a5, 8(a0)
    lw a6, 12(a0)
    mv a7, a5
    bgez a5, 1f
    neg a7, a5
1:  slli t0, a4, 2
    sub t0, a7, t0
    bgtz t0, 2f
    addi a4, a7, 3
    srli a4, a4, 2
    li t0, 0
    sw zero, 0(a0)
2:  bgez a5, 3f
    neg t0, t0
3:  add a5, a5, t0
    mul a5, a5, a4
    add a5, a5, a6
    li a7, 2000
    div a6, a5, a7
    rem a5, a5, a7
    sw t0, 8(a0)
    sw a5, 12(a0)
    mv a0, a6
    ret
.Lstop:
    sw zero, 0(a0)
    sw zero, 4(a0)
    sw zero, 8(a0)
    sw zero, 12(a0)
    sw zero, 16(a0)
.Lzero:
    li a0, 0
    ret
endfunc aui_inertia
#endif
