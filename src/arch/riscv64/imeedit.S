#include "abi.inc"
/* The expanded selection and the original endpoints must all lie on
 * UTF-8 boundaries. Unsigned range tests also reject negative counts. */
.macro boundary index
    add t0, a4, \index
    lbu t0, 0(t0)
    srli t0, t0, 6
    addi t0, t0, -2
    beqz t0, .Lbad
.endm

function aui_edit_apply_ime
    beqz a0, .Lbad
    beqz a3, .Lbad
    ld a4, 0(a0)
    beqz a4, .Lbad
    lw a5, 8(a0)
    blez a5, .Lbad
    lw a6, 12(a0)
    bgeu a6, a5, .Lbad
    add t0, a4, a6
    lbu t0, 0(t0)
    bnez t0, .Lbad
    bltu a3, a4, .Lprefix
    sub t0, a3, a4
    bltu t0, a5, .Lbad
    j .Lrange
.Lprefix:
    sub t0, a4, a3
    bgeu t0, a5, .Lrange
    mv t1, a3
1:  lbu t0, 0(t1)
    beqz t0, .Lrange
    addi t1, t1, 1
    bne t1, a4, 1b
    j .Lbad
.Lrange:
    lw t1, 16(a0)
    lw t2, 20(a0)
    bleu t1, t2, 1f
    mv t0, t1
    mv t1, t2
    mv t2, t0
1:  bgtu t2, a6, .Lbad
    boundary t1
    boundary t2
    bgtu a1, t1, .Lbad
    sub t0, a6, t2
    bgtu a2, t0, .Lbad
    sub t1, t1, a1
    add t2, t2, a2
    boundary t1
    boundary t2

    /* Validate the commit on a temporary descriptor, then publish the
     * resulting length, anchor and caret together. */
    addi sp, sp, -48
    sd a0, 32(sp)
    sd ra, 40(sp)
    sd a4, 0(sp)
    sw a5, 8(sp)
    sw a6, 12(sp)
    sw t1, 16(sp)
    sw t2, 20(sp)
    sd zero, 24(sp)
    mv a0, sp
    mv a1, a3
    call aui_edit_insert
    ld a1, 32(sp)
    ld ra, 40(sp)
    beqz a0, 1f
    lw a2, 12(sp)
    ld a3, 16(sp)
    sw a2, 12(a1)
    sd a3, 16(a1)
1:  addi sp, sp, 48
    ret
.Lbad:
    li a0, 0
    ret
endfunc aui_edit_apply_ime
