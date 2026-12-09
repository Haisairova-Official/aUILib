#include "abi.inc"

#if !defined(AUI_SELECT) || defined(AUI_USE_ANIMATE)
function aui_animate
    beqz a0, .Lzero
    bgez a1, 1f
    li a1, 0
1:  li t0, 1000
    ble a1, t0, 2f
    mv a1, t0
2:  lw t0, 8(a0)
    lw t1, 4(a0)
    beq a1, t0, .Ladvance
    lw t1, 0(a0)
    sw t1, 4(a0)
    sw a1, 8(a0)
    sw zero, 12(a0)
.Ladvance:
    beq a1, t1, .Lfinish
    /* Unsigned durations are sign-extended by the RV64 calling convention. */
    slli a2, a2, 32
    srli a2, a2, 32
    slli a3, a3, 32
    srli a3, a3, 32
    lwu t0, 12(a0)
    add t0, t0, a2
    bgeu t0, a3, .Lfinish
    sw t0, 12(a0)
    fcvt.d.wu ft0, t0
    fcvt.d.wu ft1, a3
    fdiv.d ft0, ft0, ft1
    fmul.d ft1, ft0, ft0
    fadd.d ft0, ft0, ft0
    li t0, 3
    fcvt.d.w ft2, t0
    fsub.d ft0, ft2, ft0
    fmul.d ft1, ft1, ft0
    subw a1, a1, t1
    fcvt.d.w ft0, a1
    fmul.d ft0, ft0, ft1
    fcvt.w.d t0, ft0, rne
    addw t0, t0, t1
    sw t0, 0(a0)
    li a0, 1
    ret
.Lfinish:
    sw a1, 0(a0)
    sw a1, 4(a0)
    sw a3, 12(a0)
.Lzero:
    li a0, 0
    ret
endfunc aui_animate
#endif

#if !defined(AUI_SELECT) || defined(AUI_USE_CROSSFADE)
function aui_crossfade
    beqz a0, .Lfade_done
    beqz a1, .Lfade_done
    blez a2, .Lfade_done
    blez a3, .Lfade_done
    li a4, 256
    ble a3, a4, 1f
    mv a3, a4
1:  sub a4, a4, a3
    li a5, 0x00ff00ff00ff00ff
    li a6, 0x0080008000800080
.Lfade:
    lwu t0, 0(a0)
    lwu t1, 0(a1)
    slli t2, t0, 24
    or t0, t0, t2
    and t0, t0, a5
    slli t2, t1, 24
    or t1, t1, t2
    and t1, t1, a5
    mul t0, t0, a4
    mul t1, t1, a3
    add t0, t0, t1
    add t0, t0, a6
    srli t0, t0, 8
    and t0, t0, a5
    srli t1, t0, 24
    or t0, t0, t1
    sw t0, 0(a0)
    addi a0, a0, 4
    addi a1, a1, 4
    addi a2, a2, -1
    bnez a2, .Lfade
.Lfade_done:
    ret
endfunc aui_crossfade
#endif

#if !defined(AUI_SELECT) || defined(AUI_USE_MATTE)
function aui_matte
    beqz a0, .Lmatte_done
    beqz a1, .Lmatte_done
    blez a2, .Lmatte_done
.Lmatte:
    li t0, 255
    .irp n, 0,1,2
        lbu t1, \n(a0)
        lbu t2, \n(a1)
        sub t1, t1, t2
        ble t0, t1, 1f
        mv t0, t1
1:
    .endr
    bgez t0, 2f
    li t0, 0
2:  lw t1, 0(a1)
    li t2, -16777216
    or t1, t1, t2
    slli t0, t0, 24
    xor t1, t1, t0
    sw t1, 0(a0)
    addi a0, a0, 4
    addi a1, a1, 4
    addi a2, a2, -1
    bnez a2, .Lmatte
.Lmatte_done:
    ret
endfunc aui_matte
#endif
