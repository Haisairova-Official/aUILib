#include "abi.inc"
#if !defined(AUI_SELECT) || defined(AUI_USE_LEGACY)
function aui_paint
    li a4, 96
    tail aui_paint_dpi
endfunc aui_paint
#endif

/* Stack: scratch rectangle, crossfade pixels, centre, saved registers.
 * s0 surface, s1 control, s2 palette, s3 flags, s4 body colour,
 * s5 kind or value, s6 radius, s7 hover, s8 ring, s9 inset. */
.macro metric dst, dip
    li t0, \dip
    mulw t0, a4, t0
    addi t0, t0, 48
    divu \dst, t0, t1
.endm
.macro fill radius, colour
    .ifc \radius,circle
        li a2, 16384
    .else
        mv a2, \radius
    .endif
    .ifc \colour,body
        mv a3, s4
    .else
        lw a3, \colour(s2)
    .endif
    jal ra, .Ldraw
.endm

function aui_paint_dpi
    beqz a1, .Lreturn
    beqz a2, .Lreturn
    addi sp, sp, -128
    sd s0, 32(sp)
    sd s1, 40(sp)
    sd s2, 48(sp)
    sd s3, 56(sp)
    sd s4, 64(sp)
    sd s5, 72(sp)
    sd s6, 80(sp)
    sd s7, 88(sp)
    sd s8, 96(sp)
    sd s9, 104(sp)
    sd ra, 112(sp)
    mv s0, a0
    mv s1, a1
    mv s2, a2
    mv s3, a3
    li t0, 48
    bge a4, t0, 1f
    mv a4, t0
1:  li t0, 768
    ble a4, t0, 2f
    mv a4, t0
2:  li t1, 96
    metric s8, 2
    metric s6, 8
#if !defined(AUI_SELECT) || defined(AUI_USE_SWITCH) || defined(AUI_USE_SLIDER)
    metric s7, 1
    metric s9, 4
#endif
    lw s4, 0(s2)
    andi t0, s3, 1
    beqz t0, 1f
    lw s4, 4(s2)
1:  andi t0, s3, 2
    beqz t0, 2f
    lw s4, 8(s2)
2:  lw s5, 16(s1)
    jal ra, .Lcopy
#if !defined(AUI_SELECT) || defined(AUI_USE_CHECKBOX)
    li t0, 4
    beq s5, t0, .Lchoice
#endif
#if !defined(AUI_SELECT) || defined(AUI_USE_RADIO)
    li t0, 5
    beq s5, t0, .Lchoice
#endif
#if !defined(AUI_SELECT) || defined(AUI_USE_SLIDER)
    li t0, 3
    beq s5, t0, .Lslider
#endif
    li t0, 1
#if !defined(AUI_SELECT) || defined(AUI_USE_SWITCH)
    beq s5, t0, 1f
    li t0, 2
    bne s5, t0, .Ldone
    li s6, 16384
1:
#else
    bne s5, t0, .Ldone
#endif
    andi t0, s3, 4
    beqz t0, .Lbody
    neg a0, s8
    jal ra, .Linset
    mv a2, s6
    li t0, 1
    bne s5, t0, 1f
    add a2, a2, s8
1:  lw a3, 20(s2)
    jal ra, .Ldraw
    jal ra, .Lcopy
.Lbody:
#if !defined(AUI_SELECT) || defined(AUI_USE_SWITCH)
    li t0, 2
    beq s5, t0, .Lswitch
#endif
    fill s6, body
    j .Ldone
#if !defined(AUI_SELECT) || defined(AUI_USE_SWITCH)
.Lswitch:
    lw s5, 20(s1)
    li t0, 1000
    andi t1, s3, 8
    bnez t1, 1f
    beqz s5, 2f
    mv s5, t0
    j 2f
1:  bgez s5, 3f
    li s5, 0
3:  ble s5, t0, 2f
    mv s5, t0
2:  lw t1, 12(s2)
    sw t1, 16(sp)
    sw s4, 20(sp)
    addi a0, sp, 16
    addi a1, sp, 20
    li a2, 1
    slli a3, s5, 8
    addi a3, a3, 500
    divu a3, a3, t0
    call aui_crossfade
    li a2, 16384
    lw a3, 16(sp)
    jal ra, .Ldraw
    mv a0, s9
    jal ra, .Linset
    lw t0, 8(sp)
    lw t1, 12(sp)
    subw t0, t0, t1
    mulw t0, t0, s5
    addiw t0, t0, 500
    li t2, 1000
    divw t0, t0, t2
    lw t2, 0(sp)
    addw t2, t2, t0
    sw t2, 0(sp)
    sw t1, 8(sp)
    jal ra, .Lgrow
    fill circle, 16
    j .Ldone
#endif
#if !defined(AUI_SELECT) || defined(AUI_USE_SLIDER)
.Lslider:
    li t1, 96
    metric s6, 9
    lw t0, 8(s1)
    subw t0, t0, s6
    subw t0, t0, s6
    blez t0, .Ldone
    lw s5, 20(s1)
    li t1, 100
    bgez s5, 1f
    li s5, 0
1:  ble s5, t1, 2f
    mv s5, t1
2:  mulw s5, s5, t0
    addiw s5, s5, 50
    divuw s5, s5, t1
    lw t1, 0(s1)
    lw t2, 4(s1)
    addw t1, t1, s6
    lw t3, 12(s1)
    sraiw t3, t3, 1
    addw t2, t2, t3
    sw t2, 24(sp)
    srli t3, s9, 1
    subw t2, t2, t3
    sw t1, 0(sp)
    sw t2, 4(sp)
    sw t0, 8(sp)
    sw s9, 12(sp)
    fill circle, 12
    sw s5, 8(sp)
    fill circle, body
    lw t0, 0(s1)
    addw t0, t0, s5
    lw t1, 24(sp)
    subw t1, t1, s6
    slli t2, s6, 1
    sw t0, 0(sp)
    sw t1, 4(sp)
    sw t2, 8(sp)
    sw t2, 12(sp)
    andi t0, s3, 4
    beqz t0, 1f
    neg a0, s8
    jal ra, .Linset
    fill circle, 20
    mv a0, s8
    jal ra, .Linset
1:  fill circle, 16
    mv a0, s9
    jal ra, .Linset
    jal ra, .Lgrow
    fill circle, body
    j .Ldone
#endif

#if !defined(AUI_SELECT) || defined(AUI_USE_CHECKBOX) || defined(AUI_USE_RADIO)
.Lchoice:
    lw s7, 8(s1)
    lw t0, 12(s1)
    ble s7, t0, 1f
    mv s7, t0
1:  li t0, 5
    blt s7, t0, .Ldone
    srli s6, s7, 2
    bne s5, t0, 2f
    li s6, 16384
2:  andi t0, s3, 4
    beqz t0, 3f
    neg a0, s8
    jal ra, .Linset
    fill s6, 20
    jal ra, .Lcopy
3:  fill s6, body
    lw t0, 20(s1)
    bnez t0, .Lchecked
    mv a0, s8
    jal ra, .Linset
    fill s6, 12
    j .Ldone
.Lchecked:
#if !defined(AUI_SELECT) || defined(AUI_USE_RADIO)
    li t0, 5
    bne s5, t0, 1f
    srli a0, s7, 2
    jal ra, .Linset
    fill s6, 16
    j .Ldone
1:
#endif
#if !defined(AUI_SELECT) || defined(AUI_USE_CHECKBOX)
    srli t0, s7, 3
    ori t0, t0, 1
    sw t0, 8(sp)
    sw t0, 12(sp)
    srli t0, t0, 1
    lw t1, 0(sp)
    lw t2, 4(sp)
    srli t3, s7, 2
    addw t1, t1, t3
    srli s7, s7, 1
    addw t2, t2, s7
    subw t1, t1, t0
    subw t2, t2, t0
    sw t1, 0(sp)
    sw t2, 4(sp)
    srli s5, s7, 2
    li s4, 0
2:  fill s6, 16
    lw t0, 0(sp)
    lw t1, 4(sp)
    addiw t0, t0, 1
    li t2, 1
    bltu s4, s5, 3f
    li t2, -1
3:  addw t1, t1, t2
    sw t0, 0(sp)
    sw t1, 4(sp)
    addi s4, s4, 1
    ble s4, s7, 2b
#endif
#endif
.Ldone:
    ld s0, 32(sp)
    ld s1, 40(sp)
    ld s2, 48(sp)
    ld s3, 56(sp)
    ld s4, 64(sp)
    ld s5, 72(sp)
    ld s6, 80(sp)
    ld s7, 88(sp)
    ld s8, 96(sp)
    ld s9, 104(sp)
    ld ra, 112(sp)
    addi sp, sp, 128
.Lreturn:
    ret
.Ldraw:
    mv a0, s0
    mv a1, sp
    tail aui_round
.Lcopy:
    lw t0, 0(s1)
    lw t1, 4(s1)
    lw t2, 8(s1)
    lw t3, 12(s1)
    sw t0, 0(sp)
    sw t1, 4(sp)
    sw t2, 8(sp)
    sw t3, 12(sp)
    ret
#if !defined(AUI_SELECT) || defined(AUI_USE_SLIDER) || defined(AUI_USE_SWITCH)
.Lgrow:
    andi t0, s3, 3
    beqz t0, .Lreturn
    neg a0, s7
#endif
.Linset:
    lw t0, 0(sp)
    lw t1, 4(sp)
    lw t2, 8(sp)
    lw t3, 12(sp)
    addw t0, t0, a0
    addw t1, t1, a0
    slliw a0, a0, 1
    subw t2, t2, a0
    subw t3, t3, a0
    sw t0, 0(sp)
    sw t1, 4(sp)
    sw t2, 8(sp)
    sw t3, 12(sp)
    ret
endfunc aui_paint_dpi
