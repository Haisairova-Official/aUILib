#include "abi.inc"
/* Caller-owned UTF-8 buffer, signed 32-bit byte counts and positions. */
.equ CAP, 8
.equ LEN, 12
.equ CUR, 16
.equ ANC, 20
.equ OFF, 24

function aui_edit_init
    beqz a0, 1f
    beqz a1, 1f
    blez a2, 1f
    sd a1, 0(a0)
    sw a2, CAP(a0)
    sw zero, LEN(a0)
    sd zero, CUR(a0)
    sw zero, OFF(a0)
    sb zero, 0(a1)
    li a0, 1
    ret
1:  li a0, 0
    ret
endfunc aui_edit_init

#if !defined(AUI_SELECT) || defined(AUI_USE_MULTILINE)
function aui_edit_insert_lines
    li a7, 1
    j .Linsert
endfunc aui_edit_insert_lines
#endif
function aui_edit_insert
#if !defined(AUI_SELECT) || defined(AUI_USE_MULTILINE)
    li a7, 0
.Linsert:
#endif
    beqz a1, .Lbad
    lw a2, CUR(a0)
    lw a3, ANC(a0)
    bleu a2, a3, 1f
    mv t0, a2
    mv a2, a3
    mv a3, t0
1:  lw a4, CAP(a0)
    lw a5, LEN(a0)
    sub a5, a5, a3             /* retained suffix, without NUL */
    sub a4, a4, a2
    sub a4, a4, a5             /* room for the replacement and NUL */
    mv a6, a1
/* Validate before writing. Disallow control characters, overlong forms,
 * surrogate code points and sequences above U+10FFFF. */
.Lscan:
    sub t4, a6, a1
    bgeu t4, a4, .Lbad
    lbu t0, 0(a6)
    beqz t0, .Lreplace
    addi a6, a6, 1
#if !defined(AUI_SELECT) || defined(AUI_USE_MULTILINE)
    beqz a7, 1f
    addi t1, t0, -9
    sltiu t1, t1, 2
    bnez t1, .Lscan
1:
#endif
    li t3, 32
    bltu t0, t3, .Lbad
    li t3, 127
    bltu t0, t3, .Lscan
    li t3, 244
    bgtu t0, t3, .Lbad
    li t3, 194
    bltu t0, t3, .Lbad
    lbu t1, 0(a6)
    li t2, 1
    beq t0, t3, .Lmin160
    li t3, 224
    bltu t0, t3, .Lcont
    li t2, 2
    beq t0, t3, .Lmin160
    li t3, 237
    bne t0, t3, 1f
    li t3, 160
    bgeu t1, t3, .Lbad
1:  li t3, 240
    bltu t0, t3, .Lcont
    li t2, 3
    bne t0, t3, 2f
    li t3, 144
    bltu t1, t3, .Lbad
2:  li t3, 244
    bne t0, t3, .Lcont
    li t3, 144
    bgeu t1, t3, .Lbad
    j .Lcont
.Lmin160:
    li t3, 160
    bltu t1, t3, .Lbad
.Lcont:
    lbu t1, 0(a6)
    srli t1, t1, 6
    addi t1, t1, -2
    bnez t1, .Lbad
    addi a6, a6, 1
    addi t2, t2, -1
    bnez t2, .Lcont
    j .Lscan
.Lbad:
    li a0, 0
    ret
.Lreplace:
    ld t0, 0(a0)
    add t1, a2, t4
    sw t1, CUR(a0)
    sw t1, ANC(a0)
    add t2, t1, a5
    sw t2, LEN(a0)
    add a2, t0, a2
    add a3, t0, a3
    add a4, t0, t1
    beq a4, a3, .Lcopy
    bltu a4, a3, .Lforward
    /* Move suffix and NUL from the end if the replacement grows. */
    add a3, a3, a5
    add a4, a4, a5
1:  lbu t1, 0(a3)
    sb t1, 0(a4)
    addi a3, a3, -1
    addi a4, a4, -1
    addi a5, a5, -1
    bgez a5, 1b
    j .Lcopy
.Lforward:
    lbu t1, 0(a3)
    sb t1, 0(a4)
    addi a3, a3, 1
    addi a4, a4, 1
    addi a5, a5, -1
    bgez a5, .Lforward
.Lcopy:
    beq a1, a6, 2f
1:  lbu t1, 0(a1)
    sb t1, 0(a2)
    addi a1, a1, 1
    addi a2, a2, 1
    bne a1, a6, 1b
2:  li a0, 1
    ret
endfunc aui_edit_insert

function aui_edit_move
    lw a3, LEN(a0)
    bgez a1, 1f
    li a1, 0
1:  ble a1, a3, 2f
    mv a1, a3
2:  ld a4, 0(a0)
3:  beqz a1, 4f
    add a5, a4, a1
    lbu a5, 0(a5)
    srli a5, a5, 6
    addi a5, a5, -2
    bnez a5, 4f
    addi a1, a1, -1
    j 3b
4:  sw a1, CUR(a0)
    bnez a2, 5f
    sw a1, ANC(a0)
5:  ret
endfunc aui_edit_move

function aui_edit_key
    addi a3, a1, -1
    li t0, 7
    bgeu a3, t0, .Lkeyret
    lw a4, CUR(a0)
    lw a5, ANC(a0)
    lw a6, LEN(a0)
    bne a1, t0, 1f
    sw zero, ANC(a0)
    sw a6, CUR(a0)
    ret
1:  li t0, 3
    beq a1, t0, .Lhome
    li t0, 4
    beq a1, t0, .Lend
    beq a4, a5, .Lstep
    li t0, 5
    bgeu a1, t0, .Lerase
    bnez a2, .Lstep
    andi t0, a1, 1
    slt t1, a4, a5
    beq t0, t1, .Lmove
    mv a4, a5
    j .Lmove
.Lstep:
    ld a7, 0(a0)
    andi t0, a1, 1
    beqz t0, .Lright
1:  beqz a4, .Lmove
    addi a4, a4, -1
    add a3, a7, a4
    lbu a3, 0(a3)
    srli a3, a3, 6
    addi a3, a3, -2
    beqz a3, 1b
    j .Lmove
.Lright:
    bgeu a4, a6, .Lmove
    addi a4, a4, 1
    add a3, a7, a4
    lbu a3, 0(a3)
    srli a3, a3, 6
    addi a3, a3, -2
    beqz a3, .Lright
    j .Lmove
.Lhome:
    li a6, 0
.Lend:
    mv a4, a6
.Lmove:
    sw a4, CUR(a0)
    li t0, 5
    bgeu a1, t0, .Lerase
    bnez a2, .Lkeyret
    sw a4, ANC(a0)
.Lkeyret:
    ret
.Lerase:
    lla a1, .Lempty
    tail aui_edit_insert
.Lempty:
    .byte 0
endfunc aui_edit_key

function aui_edit_reveal
    bltz a1, 2f
    blez a2, 2f
    lw a3, OFF(a0)
    blt a1, a3, 1f
    sub a1, a1, a2
    addi a1, a1, 1
    blt a1, a3, 2f
1:  sw a1, OFF(a0)
2:  ret
endfunc aui_edit_reveal

#if !defined(AUI_SELECT) || defined(AUI_USE_EDITPAINT)
/* Incoming stack slot zero is the theme. Save the remaining host-shaped
 * positions before raster calls and use a 16-byte AuiRect on the stack. */
function aui_edit_paint
    addi sp, sp, -96
    sd s0, 16(sp)
    sd s1, 24(sp)
    sd s2, 32(sp)
    sd s3, 40(sp)
    sd s4, 48(sp)
    sd s5, 56(sp)
    sd s6, 64(sp)
    sd s7, 72(sp)
    sd s8, 80(sp)
    sd ra, 88(sp)
    mv s0, a0
    mv s1, a1
    mv s2, a2
    ld s3, 96(sp)
    mv s4, a4
    mv s5, a5
    mv s6, a6
    mv s7, a7
    lw s8, OFF(a3)
    li a2, 6
    lw a3, 12(s3)
    beqz s6, 1f
    lw a3, 20(s3)
1:  call aui_round
    lw t0, 0(s1)
    lw t1, 4(s1)
    lw t2, 8(s1)
    lw t3, 12(s1)
    addiw t0, t0, 1
    addiw t1, t1, 1
    addiw t2, t2, -2
    blez t2, .Lpaintdone
    addiw t3, t3, -2
    blez t3, .Lpaintdone
    sw t0, 0(sp)
    sw t1, 4(sp)
    sw t2, 8(sp)
    sw t3, 12(sp)
    mv a0, s0
    mv a1, sp
    li a2, 5
    lw a3, 0(s3)
    call aui_round
    beqz s6, .Lpaintdone
    lw t0, 0(s2)
    lw t1, 4(s2)
    lw t2, 8(s2)
    lw t3, 12(s2)
    blez t2, .Lpaintdone
    sw t1, 4(sp)
    sw t3, 12(sp)
    subw s4, s4, s8
    bgez s4, 1f
    li s4, 0
1:  ble s4, t2, 2f
    mv s4, t2
2:  subw s5, s5, s8
    bgez s5, 3f
    li s5, 0
3:  ble s5, t2, 4f
    mv s5, t2
4:  beq s4, s5, .Lcaret
    sub t1, s5, s4
    bltz t1, 5f
    add t0, t0, s4
    j 6f
5:  neg t1, t1
    add t0, t0, s5
6:  sw t0, 0(sp)
    sw t1, 8(sp)
    mv a0, s0
    mv a1, sp
    li a2, 0
    lw a3, 4(s3)
    call aui_round
.Lcaret:
    beqz s7, .Lpaintdone
    lw t0, 8(s2)
    bge s4, t0, .Lpaintdone
    lw t0, 0(s2)
    add t0, t0, s4
    sw t0, 0(sp)
    li t0, 1
    sw t0, 8(sp)
    mv a0, s0
    mv a1, sp
    li a2, 0
    lw a3, 16(s3)
    call aui_round
.Lpaintdone:
    ld s0, 16(sp)
    ld s1, 24(sp)
    ld s2, 32(sp)
    ld s3, 40(sp)
    ld s4, 48(sp)
    ld s5, 56(sp)
    ld s6, 64(sp)
    ld s7, 72(sp)
    ld s8, 80(sp)
    ld ra, 88(sp)
    addi sp, sp, 96
    ret
endfunc aui_edit_paint
#endif
