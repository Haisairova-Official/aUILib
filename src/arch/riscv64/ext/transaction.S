#include "../abi.inc"

#if !defined(AUI_SELECT) || defined(AUI_USE_TEXTINDEX)
/* One counter per unit on the stack. a2 and a3 point to the requested
 * source and destination counters throughout the validation pass. */
function aui_text_index
    addi sp, sp, -16
    beqz a0, .Linvalid
    bltz a1, .Linvalid
    or t0, a2, a3
    sltiu t0, t0, 4
    beqz t0, .Linvalid
    ld a4, 0(a0)
    beqz a4, .Linvalid
    lw a5, 20(a0)
    bltz a5, .Linvalid
    li a6, 0
    li a7, 0
    li t0, 3
    beq a2, t0, .Lmap
    bne a3, t0, .Lstart
.Lmap:
    ld a6, 8(a0)
    beqz a6, .Linvalid
    lw a7, 16(a0)
    blez a7, .Linvalid
    lw t0, 0(a6)
    bnez t0, .Linvalid
.Lstart:
    slli a2, a2, 2
    slli a3, a3, 2
    add a2, a2, sp
    add a3, a3, sp
    li t0, 0                    /* byte */
    li t1, 0                    /* UTF-16 */
    li t2, 0                    /* scalar */
    li t3, 0                    /* next map index */
    li a0, -1
.Lpoint:
    li t4, -1
    beqz a6, .Lmatch
    bgeu t3, a7, .Linvalid
    lw t5, 0(a6)
    blt t5, t0, .Linvalid
    bne t5, t0, .Lmatch
    mv t4, t3
    addi t3, t3, 1
    addi a6, a6, 4
.Lmatch:
    sw t0, 0(sp)
    sw t1, 4(sp)
    sw t2, 8(sp)
    sw t4, 12(sp)
    lw t5, 0(a2)
    bne t5, a1, 1f
    lw a0, 0(a3)
1:  beq t0, a5, .Lend
    lbu t4, 0(a4)
    beqz t4, .Linvalid
    addi t0, t0, 1
    addi t1, t1, 1
    addi t2, t2, 1
    addi a4, a4, 1
    li t6, 128
    bltu t4, t6, .Lpoint
    li t6, 194
    bltu t4, t6, .Linvalid
    li t6, 244
    bgtu t4, t6, .Linvalid
    bgeu t0, a5, .Linvalid
    li t6, 224
    bltu t4, t6, .Ltwo
    lbu t5, 0(a4)
    bne t4, t6, 1f
    li t6, 160
    bltu t5, t6, .Linvalid
1:  li t6, 237
    bne t4, t6, 2f
    li t6, 160
    bgeu t5, t6, .Linvalid
2:  li t6, 240
    bltu t4, t6, .Lthree
    addi t1, t1, 1
    bne t4, t6, 3f
    li t6, 144
    bltu t5, t6, .Linvalid
3:  li t6, 244
    bne t4, t6, .Lfour
    li t6, 144
    bgeu t5, t6, .Linvalid
.Lfour:
    li t5, 3
    j .Lcont
.Lthree:
    li t5, 2
    j .Lcont
.Ltwo:
    li t5, 1
.Lcont:
    bgeu t0, a5, .Linvalid
    lbu t4, 0(a4)
    srli t4, t4, 6
    addi t4, t4, -2
    bnez t4, .Linvalid
    addi t0, t0, 1
    addi a4, a4, 1
    addi t5, t5, -1
    bnez t5, .Lcont
    j .Lpoint
.Lend:
    beq t3, a7, .Lreturn
.Linvalid:
    li a0, -1
.Lreturn:
    addi sp, sp, 16
    ret
endfunc aui_text_index
#endif

#if !defined(AUI_SELECT) || defined(AUI_USE_TRANSACTION)
/* s0=editor, s1=composition, s2=change, s3=preedit, s4=byte length. */
function aui_transaction
    addi sp, sp, -80
    sd s0, 32(sp)
    sd s1, 40(sp)
    sd s2, 48(sp)
    sd s3, 56(sp)
    sd s4, 64(sp)
    sd ra, 72(sp)
    beqz a0, .Lreject
    beqz a1, .Lreject
    beqz a2, .Lreject
    mv s0, a0
    mv s1, a1
    mv s2, a2
    lw a3, 16(s1)
    blez a3, .Lreject
    lw a4, 16(s2)
    bne a3, a4, .Lstale
    ld a3, 8(s1)
    ld a4, 8(s2)
    bne a3, a4, .Lstale
    li a4, -1
    beq a3, a4, .Lreject
    ld s3, 0(s1)
    beqz s3, .Lreject
    lw a3, 20(s1)
    blez a3, .Lreject
    lw a4, 24(s1)
    bgeu a4, a3, .Lreject
    add a5, s3, a4
    lbu a5, 0(a5)
    bnez a5, .Lreject
    ld a0, 0(s0)
    beqz a0, .Lreject
    lw a6, 8(s0)
    blez a6, .Lreject
    lw s4, 12(s0)
    bgeu s4, a6, .Lreject
    add a5, a0, s4
    lbu a5, 0(a5)
    bnez a5, .Lreject
    bltu s3, a0, 1f
    sub a5, s3, a0
    bltu a5, a6, .Lreject
    j 2f
1:  sub a5, a0, s3
    bltu a5, a3, .Lreject
2:  lw a5, 20(s2)
    li t0, 4
    beq a5, t0, .Lclear
    li t0, 3
    beq a5, t0, .Lcheck
    li t0, 1
    beq a5, t0, .Lpreedit
    li t0, 2
    beq a5, t0, .Lcommit
    li t0, 5
    bne a5, t0, .Lreject
    bnez a4, .Lstale
    ld t0, 24(s2)
    bnez t0, .Lreject
.Lcommit:
    mv a0, s0
    lw a1, 24(s2)
    lw a2, 28(s2)
    ld a3, 0(s2)
    call aui_edit_apply_ime
    beqz a0, .Lreject
    j .Lclear
.Lpreedit:
    ld a0, 0(s2)
    beqz a0, .Lreject
    li s4, 0
1:  bgeu s4, a3, .Lreject
    add a4, a0, s4
    lbu a4, 0(a4)
    beqz a4, .Lcheck
    addi s4, s4, 1
    j 1b
.Lcheck:
    sd a0, 0(sp)
    sd zero, 8(sp)
    sw zero, 16(sp)
    sw s4, 20(sp)
    mv a0, sp
    li a1, 0
    li a2, 0
    li a3, 0
    call aui_text_index
    bnez a0, .Lreject
    ld a0, 0(sp)
    lw a1, 32(s2)
    lw a2, 36(s2)
    lw a3, 20(s2)
    li t0, 1
    bne a3, t0, .Lbounds
    and a4, a1, a2
    addi a4, a4, 1
    beqz a4, .Lcopy
.Lbounds:
    bgtu a1, s4, .Lreject
    bgtu a2, s4, .Lreject
    add a4, a0, a1
    lbu a4, 0(a4)
    srli a4, a4, 6
    addi a4, a4, -2
    beqz a4, .Lreject
    add a4, a0, a2
    lbu a4, 0(a4)
    srli a4, a4, 6
    addi a4, a4, -2
    beqz a4, .Lreject
    beq a3, t0, .Lcopy
    sw a1, 16(s0)
    sw a2, 20(s0)
    j .Lclear
.Lcopy:
    mv a3, s3
    mv a4, s4
    bleu s3, a0, .Lforward
    add a0, a0, s4
    add a3, a3, s4
1:  lbu a5, 0(a0)
    sb a5, 0(a3)
    addi a0, a0, -1
    addi a3, a3, -1
    addi a4, a4, -1
    bgez a4, 1b
    j .Lcopied
.Lforward:
    lbu a5, 0(a0)
    sb a5, 0(a3)
    addi a0, a0, 1
    addi a3, a3, 1
    addi a4, a4, -1
    bgez a4, .Lforward
.Lcopied:
    sw s4, 24(s1)
    sw a1, 28(s1)
    sw a2, 32(s1)
    j .Lsuccess
.Lclear:
    sb zero, 0(s3)
    sw zero, 24(s1)
    sw zero, 28(s1)
    sw zero, 32(s1)
.Lsuccess:
    ld a3, 8(s1)
    addi a3, a3, 1
    sd a3, 8(s1)
    li a0, 1
    j .Ldone
.Lstale:
    li a0, -1
    j .Ldone
.Lreject:
    li a0, 0
.Ldone:
    ld s0, 32(sp)
    ld s1, 40(sp)
    ld s2, 48(sp)
    ld s3, 56(sp)
    ld s4, 64(sp)
    ld ra, 72(sp)
    addi sp, sp, 80
    ret
endfunc aui_transaction
#endif
