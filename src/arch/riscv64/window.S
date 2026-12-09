#include "abi.inc"
#if !defined(AUI_SELECT) || defined(AUI_USE_FOCUS)
function aui_focus_next
    beqz a0, 3f
    li a3, 1
    beqz a2, 1f
    li a3, -1
1:  sltiu a4, a1, 64
    bnez a4, 2f
    seqz a1, a2
    neg a1, a1
2:  add a1, a1, a3
    andi a1, a1, 63
    srl a4, a0, a1
    andi a4, a4, 1
    beqz a4, 2b
    mv a0, a1
    ret
3:  li a0, -1
    ret
endfunc aui_focus_next
#endif

#if !defined(AUI_SELECT) || defined(AUI_USE_HIT)
function aui_hit
    blez a1, 3f
    slli a4, a1, 4
    add a0, a0, a4
1:  addi a0, a0, -16
    lw a4, 0(a0)
    lw a5, 8(a0)
    subw a4, a2, a4
    bgeu a4, a5, 2f
    lw a4, 4(a0)
    lw a5, 12(a0)
    subw a4, a3, a4
    bltu a4, a5, 4f
2:  addi a1, a1, -1
    bnez a1, 1b
3:  li a1, 0
4:  mv a0, a1
    ret
endfunc aui_hit
#endif

#if !defined(AUI_SELECT) || defined(AUI_USE_FRAME)
function aui_frame_hit
    lw a3, 0(a0)
    lw a4, 4(a0)
    bgeu a1, a3, .Lclient
    bgeu a2, a4, .Lclient
    lw a5, 8(a0)
    subw a3, a3, a5
    subw a4, a4, a5
    sltu a6, a1, a5
    sltu a7, a1, a3
    add t0, a6, a7
    bltu a2, a5, .Lnorth
    bgeu a2, a4, .Lsouth
    bnez a6, .Lwest
    beqz a7, .Least
    lw a4, 12(a0)
    bgeu a1, a4, .Lclient
    lw a4, 16(a0)
    sltu a0, a2, a4
    ret
.Lnorth:
    li a0, 4
    sub a0, a0, t0
    ret
.Lsouth:
    addi a0, t0, 6
    ret
.Lwest:
    li a0, 9
    ret
.Least:
    li a0, 5
    ret
.Lclient:
    li a0, 0
    ret
endfunc aui_frame_hit
#endif

#if !defined(AUI_SELECT) || defined(AUI_USE_CAPTION)
function aui_caption_layout
    lw a2, 0(a0)
    lw a3, 4(a0)
    lw a4, 8(a0)
    lw a5, 12(a0)
    lw a6, 16(a0)
    lw a7, 20(a0)
    li a0, 3
1:  sub a2, a2, a4
    sw a2, 0(a1)
    sw a3, 4(a1)
    sw a4, 8(a1)
    sw a5, 12(a1)
    addi a1, a1, 16
    addi a0, a0, -1
    bnez a0, 1b
    blez a6, 2f
    sub a2, a2, a7
    sub a2, a2, a6
    sw a2, 0(a1)
    sw a3, 4(a1)
    sw a6, 8(a1)
    sw a5, 12(a1)
    li a0, 4
    ret
2:  sw zero, 0(a1)
    sw zero, 4(a1)
    sw zero, 8(a1)
    sw zero, 12(a1)
    li a0, 3
    ret
endfunc aui_caption_layout
#endif
