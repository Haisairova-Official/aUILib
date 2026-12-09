#include "abi.inc"
#if !defined(AUI_SELECT) || defined(AUI_USE_LEGACY)
function aui_event
    li a4, 96
    tail aui_event_dpi
endfunc aui_event
#endif

/* a0 state, a1 controls, a2 count, a3 event, a4 DPI.
 * a5 key, a6 one-based target, a7 selected control, t0 kind. */
function aui_event_dpi
    beqz a0, .Lnone
    beqz a1, .Lempty
    blez a2, .Lempty
    beqz a3, .Lnone
    lw a5, 12(a3)
    bnez a5, .Lkey
    mv a6, a2
    li t0, 24
    mul t0, t0, a2
    add a7, a1, t0
    lw t1, 0(a3)
    lw t2, 4(a3)
.Lhit:
    addi a7, a7, -24
    lw t3, 0(a7)
    lw t4, 8(a7)
    subw t3, t1, t3
    bltz t3, .Lmiss
    bge t3, t4, .Lmiss
    lw t3, 4(a7)
    lw t4, 12(a7)
    subw t3, t2, t3
    bltz t3, .Lmiss
    blt t3, t4, .Lpointer
.Lmiss:
    addi a6, a6, -1
    bnez a6, .Lhit
.Lpointer:
    sw a6, 0(a0)
    lw t1, 8(a3)
    beqz t1, .Lrelease
    lw t1, 12(a0)
    bnez t1, 1f
    sw a6, 4(a0)
    sw a6, 8(a0)
    li t1, 1
    sw t1, 12(a0)
1:
#if !defined(AUI_SELECT) || defined(AUI_USE_SLIDER)
    lw a6, 4(a0)
    j .Ltarget
#else
    j .Lnone
#endif
.Lrelease:
    lw a6, 4(a0)
    sw zero, 4(a0)
    sw zero, 12(a0)
    j .Ltarget
.Lkey:
    lw a6, 8(a0)
    li t1, 9
    beq a5, t1, .Lforward
    li t1, -9
    beq a5, t1, .Lback
.Ltarget:
    addiw t1, a6, -1
    bgeu t1, a2, .Lnone
    li t2, 24
    mul t1, t1, t2
    add a7, a1, t1
    lw t0, 16(a7)
#if !defined(AUI_SELECT) || defined(AUI_USE_SLIDER)
    li t1, 3
    beq t0, t1, .Lslider
#endif
    bnez a5, .Lpress
    lw t1, 12(a0)
    bnez t1, .Lnone
    lw t1, 0(a0)
    bne a6, t1, .Lnone
    j .Lactivate
.Lpress:
    li t1, 13
    beq a5, t1, .Lactivate
    li t1, 32
    bne a5, t1, .Lnone
.Lactivate:
    li t1, 1
    beq t0, t1, .Lchanged
#if !defined(AUI_SELECT) || defined(AUI_USE_RADIO)
    li t1, 5
    bne t0, t1, 3f
    lw t2, 20(a7)
    bnez t2, .Lnone
    mv t2, a7
1:  beq t2, a1, 2f
    lw t3, -8(t2)
    bne t3, t1, 2f
    addi t2, t2, -24
    j 1b
2:  li t3, 24
    mul t3, t3, a2
    add t3, t3, a1
4:  sw zero, 20(t2)
    addi t2, t2, 24
    bgeu t2, t3, 5f
    lw t4, 16(t2)
    beq t4, t1, 4b
5:  li t1, 1
    sw t1, 20(a7)
    j .Lchanged
3:
#endif
#if !defined(AUI_SELECT) || defined(AUI_USE_SWITCH)
    li t1, 2
    beq t0, t1, .Ltoggle
#endif
#if !defined(AUI_SELECT) || defined(AUI_USE_CHECKBOX)
    li t1, 4
    beq t0, t1, .Ltoggle
#endif
    j .Lnone
#if !defined(AUI_SELECT) || defined(AUI_USE_SWITCH) || defined(AUI_USE_CHECKBOX)
.Ltoggle:
    lw t1, 20(a7)
    xori t1, t1, 1
    sw t1, 20(a7)
#endif
.Lchanged:
    mv a0, a6
    ret
#if !defined(AUI_SELECT) || defined(AUI_USE_SLIDER)
.Lslider:
    lw t5, 20(a7)
    li t6, 100
    beqz a5, .Ldrag
    li t1, 37
    beq a5, t1, .Lleft
    li t1, 39
    bne a5, t1, .Lnone
    addiw t1, t5, 5
    blt t1, t6, .Lstore
    j .Lmax
.Lleft:
    addiw t1, t5, -5
    bgez t1, .Lstore
    j .Lzero
.Ldrag:
    li t1, 48
    bge a4, t1, 1f
    mv a4, t1
1:  li t1, 768
    ble a4, t1, 2f
    mv a4, t1
2:  li t1, 9
    mulw t1, t1, a4
    addi t1, t1, 48
    li t2, 96
    divu t2, t1, t2
    lw t3, 8(a7)
    subw t3, t3, t2
    subw t3, t3, t2
    blez t3, .Lnone
    lw t1, 0(a3)
    lw t4, 0(a7)
    subw t1, t1, t4
    subw t1, t1, t2
    blez t1, .Lzero
    bge t1, t3, .Lmax
    mulw t1, t1, t6
    srli t2, t3, 1
    addw t1, t1, t2
    divuw t1, t1, t3
    j .Lstore
.Lmax:
    mv t1, t6
    j .Lstore
.Lzero:
    li t1, 0
.Lstore:
    beq t1, t5, .Lnone
    sw t1, 20(a7)
    j .Lchanged
#endif
.Lforward:
    addiw a6, a6, 1
    bleu a6, a2, .Lfocus
    li a6, 1
    j .Lfocus
.Lback:
    addiw a6, a6, -1
    bgtz a6, .Lfocus
    mv a6, a2
.Lfocus:
    sw a6, 8(a0)
    sw zero, 0(a0)
    j .Lnone
.Lempty:
    sw zero, 0(a0)
    sw zero, 4(a0)
    sw zero, 8(a0)
    sw zero, 12(a0)
.Lnone:
    li a0, 0
    ret
endfunc aui_event_dpi
