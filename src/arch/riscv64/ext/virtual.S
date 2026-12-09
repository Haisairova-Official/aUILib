#include "../abi.inc"
/* a0 state, a1 source, a2 count, a3 pitch, a4 height, a5 optional ID
 * index, a6 first dense ID, a7 maximum pixel scroll. t6 links .Llower. */
function aui_virtual_list
    beqz a0, .Lbad
    beqz a1, .Lbad
    lw a2, 16(a1)
    lw a3, 20(a1)
    lw a4, 24(a1)
    bltz a2, .Lbad
    li t1, 16384
    addi t0, a3, -1
    bgeu t0, t1, .Lbad
    addi t0, a4, -1
    bgeu t0, t1, .Lbad
    beqz a2, .Lempty
    ld a5, 0(a1)
    ld a6, 8(a1)
    bnez a5, .Lselection
    beqz a6, .Lbad
    addi t0, a2, -1
    add t0, t0, a6
    bltu t0, a6, .Lbad
.Lselection:
    ld t0, 8(a0)
    beqz t0, 1f
    jal t6, .Llower
    bgeu t1, a2, 1f
    beq t2, t0, 2f
1:  sd zero, 8(a0)
    li t1, -1
2:  sw t1, 44(a0)
    mul a7, a2, a3
    sub a7, a7, a4
    bgez a7, 1f
    li a7, 0
1:  mv t5, a7
    lw t0, 20(a0)
    bnez t0, .Ldelta
    li t5, 0
    ld t0, 0(a0)
    beqz t0, .Ldelta
    jal t6, .Llower
    mul t5, t1, a3
    lw t0, 16(a0)
    bgez t0, 2f
    li t0, 0
2:  blt t0, a3, 3f
    addi t0, a3, -1
3:  add t5, t5, t0
    bleu t5, a7, .Ldelta
    mv t5, a7
.Ldelta:
    lw t0, 28(a1)
    add t5, t5, t0
    bgez t5, 1f
    li t5, 0
1:  sltu t0, t5, a7
    xori t0, t0, 1
    sw t0, 20(a0)
    beqz t0, 2f
    mv t5, a7
2:  divu t1, t5, a3
    remu t2, t5, a3
    sw t2, 16(a0)
    sw t1, 32(a0)
    add t2, a6, t1
    beqz a5, 3f
    slli t2, t1, 3
    add t2, t2, a5
    ld t2, 0(t2)
3:  sd t2, 0(a0)
    addi t3, t1, -2
    bgez t3, 4f
    li t3, 0
4:  sw t3, 24(a0)
    mul t4, t3, a3
    sub t4, t4, t5
    sw t4, 40(a0)
    add t4, t5, a4
    add t4, t4, a3
    addi t4, t4, -1
    divu t4, t4, a3
    bleu t4, a2, 5f
    mv t4, a2
5:  sw t4, 36(a0)
    addi t4, t4, 2
    bleu t4, a2, 6f
    mv t4, a2
6:  sw t4, 28(a0)
    sub a0, t4, t3
    ret
.Lempty:
    sd zero, 0(a0)
    sd zero, 8(a0)
    sw zero, 16(a0)
    li t0, 1
    sw t0, 20(a0)
    sd zero, 24(a0)
    sd zero, 32(a0)
    sw zero, 40(a0)
    li t0, -1
    sw t0, 44(a0)
    li a0, 0
    ret

/* Lower bound of unsigned ID t0 -> index t1 and ID t2 when in range. */
.Llower:
    li t1, 0
    bnez a5, .Lsparse
    mv t2, a6
    bleu t0, a6, .Lreturn
    mv t2, t0
    sub t1, t0, a6
    bleu t1, a2, .Lreturn
    mv t1, a2
    jr t6
.Lsparse:
    mv t3, a2
1:  bgeu t1, t3, 3f
    add t4, t1, t3
    srli t4, t4, 1
    slli t2, t4, 3
    add t2, a5, t2
    ld t2, 0(t2)
    bgeu t2, t0, 2f
    addi t1, t4, 1
    j 1b
2:  mv t3, t4
    j 1b
3:  bgeu t1, a2, .Lreturn
    slli t2, t1, 3
    add t2, a5, t2
    ld t2, 0(t2)
.Lreturn:
    jr t6
.Lbad:
    li a0, -1
    ret
endfunc aui_virtual_list
