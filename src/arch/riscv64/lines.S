#include "abi.inc"
/* a3 points at the current byte. a6 counts UTF-8 leaders in the
 * current line prefix. Keep the extend flag in a2 for aui_edit_move. */
function aui_edit_line_key
    ld a4, 0(a0)
    lw a5, 16(a0)
    add a5, a5, a4
    mv a3, a5
    li a6, 0
    li a7, 10
.Lstart:
    beq a3, a4, .Latstart
    lbu t0, -1(a3)
    beq t0, a7, .Latstart
    addi a3, a3, -1
    srli t0, t0, 6
    addi t0, t0, -2
    beqz t0, .Lstart
    addi a6, a6, 1
    j .Lstart
.Latstart:
    li t0, 1
    beq a1, t0, .Lmove
    li t0, 3
    bne a1, t0, .Lforward
    beq a3, a4, .Ldone
    addi a3, a3, -1
.Lprevious:
    beq a3, a4, .Lcolumn
    lbu t0, -1(a3)
    beq t0, a7, .Lcolumn
    addi a3, a3, -1
    j .Lprevious
.Lforward:
    mv a3, a5
1:  lbu t0, 0(a3)
    beqz t0, 2f
    beq t0, a7, 2f
    addi a3, a3, 1
    j 1b
2:  li t1, 2
    beq a1, t1, .Lmove
    li t1, 4
    bne a1, t1, .Ldone
    beqz t0, .Ldone
    addi a3, a3, 1
.Lcolumn:
    beqz a6, .Lmove
    lbu t0, 0(a3)
    beqz t0, .Lmove
    beq t0, a7, .Lmove
    addi a6, a6, -1
1:  addi a3, a3, 1
    lbu t0, 0(a3)
    srli t0, t0, 6
    addi t0, t0, -2
    beqz t0, 1b
    j .Lcolumn
.Lmove:
    sub a1, a3, a4
    tail aui_edit_move
.Ldone:
    ret
endfunc aui_edit_line_key
