#include "../abi.inc"
/* Logical focus belongs to the overlay only while choice.open is set. */
function aui_menu
    addi sp, sp, -80
    sd ra, 16(sp)
    sd s0, 24(sp)
    sd s1, 32(sp)
    sd s2, 40(sp)
    sd s3, 48(sp)
    sd s4, 56(sp)
    sd s5, 64(sp)
    beqz a0, .Lignore
    beqz a1, .Lignore
    beqz a2, .Lignore
    beqz a3, .Lignore
    mv s0, a0
    mv s1, a1
    mv s2, a2
    mv s3, a3
    lw s4, 0(s2)
    addi t0, s4, 9
    sltiu t0, t0, 9
    beqz t0, .Lignore
    li t0, -5
    beq s4, t0, .Lcancel
    li t0, -8
    beq s4, t0, .Lcancel
    lw t0, 8(s0)
    bnez t0, .Lmeasure
    li t0, -1
    beq s4, t0, .Lmeasure
    li t0, -7
    bne s4, t0, .Lignore
    lw t0, 4(s2)
    lw t1, 8(s2)
    lw t2, 16(s1)
    lw t3, 20(s1)
    subw t0, t0, t2
    subw t1, t1, t3
    lw t2, 24(s1)
    lw t3, 28(s1)
    bgeu t0, t2, .Lignore
    bgeu t1, t3, .Lignore
    li s4, -1
.Lmeasure:
    lw t0, 40(s1)
    addi t1, t0, -1
    sltiu t1, t1, 64
    beqz t1, .Lcancel
    neg t1, t0
    li s5, -1
    srl s5, s5, t1
    ld t1, 32(s1)
    and s5, s5, t1
    beqz s5, .Lcancel
    li t6, 16384
    lw t1, 44(s1)
    addi t2, t1, -1
    bgeu t2, t6, .Lcancel
    mul t0, t0, t1
    sw t0, 12(sp)
    lw t0, 24(s1)
    lw t1, 28(s1)
    bgtu t0, t6, .Lcancel
    bgtu t1, t6, .Lcancel
    lw t1, 48(s1)
    bnez t1, 1f
    mv t1, t0
1:  addi t0, t1, -1
    bgeu t0, t6, .Lcancel
    sw t1, 8(sp)
    lw a3, 52(s1)
    bgtu a3, t6, .Lcancel
    mv a0, s1
    addi a1, s1, 16
    mv a2, sp
    call aui_popup
    beqz a0, .Lcancel
    lw t0, 12(sp)
    lw t1, 44(s1)
    divu t2, t0, t1
    beqz t2, .Lcancel
    mul t3, t2, t1
    sw t3, 12(sp)
    bgez a0, 1f
    lw t1, 4(sp)
    sub t0, t0, t3
    addw t1, t1, t0
    sw t1, 4(sp)
1:  sw t2, 36(s0)
    /* AuiMenu has 4-byte alignment. Do not assume its rect is 8-aligned. */
    lw t0, 0(sp)
    lw t1, 4(sp)
    lw t2, 8(sp)
    lw t3, 12(sp)
    sw t0, 16(s0)
    sw t1, 20(s0)
    sw t2, 24(s0)
    sw t3, 28(s0)
    lw t0, 8(s0)
    bnez t0, 2f
    lw t0, 0(s3)
    sw t0, 12(s0)
    sw zero, 32(s0)
2:  lw t0, 56(s1)
    sw t0, 0(s3)
    li t0, -4
    blt s4, t0, .Lrefresh
    mv a0, s0
    mv a1, s5
    mv a2, s4
    call aui_select
    lw t0, 8(s0)
    beqz t0, .Lactivated
.Lrefresh:
    lw t0, 4(s0)
    sltiu t1, t0, 64
    beqz t1, 1f
    srl t1, s5, t0
    andi t1, t1, 1
    bnez t1, .Lreveal
1:  mv a0, s0
    mv a1, s5
    li a2, -1
    call aui_select
    lw t0, 4(s0)
.Lreveal:
    lw t1, 40(s1)
    lw t2, 32(s0)
    lw t3, 36(s0)
    sub t1, t1, t3
    bleu t2, t1, 1f
    mv t2, t1
1:  bleu t2, t0, 2f
    mv t2, t0
2:  addi t0, t0, 1
    sub t0, t0, t3
    bge t2, t0, 3f
    mv t2, t0
3:  sw t2, 32(s0)
    li t0, -6
    beq s4, t0, .Lpoint
    li t0, -7
    bne s4, t0, .Lhandled
.Lpoint:
    lw t0, 4(s2)
    lw t1, 8(s2)
    lw t3, 16(s0)
    lw t4, 20(s0)
    subw t0, t0, t3
    subw t1, t1, t4
    lw t3, 24(s0)
    lw t4, 28(s0)
    bgeu t0, t3, .Loutside
    bgeu t1, t4, .Loutside
    lw t0, 44(s1)
    divu t1, t1, t0
    add a2, t1, t2
    srl t0, s5, a2
    andi t0, t0, 1
    beqz t0, .Lhandled
    li t0, -7
    beq s4, t0, 1f
    sw a2, 4(s0)
    j .Lhandled
1:  mv a0, s0
    mv a1, s5
    call aui_select
.Lactivated:
    lw a0, 0(s0)
    addi a0, a0, 1
    j .Lrestore
.Loutside:
    li t0, -7
    bne s4, t0, .Lhandled
.Lcancel:
    lw t0, 8(s0)
    beqz t0, .Lignore
    mv a0, s0
    li a1, 0
    li a2, -5
    call aui_select
    li a0, -2
.Lrestore:
    lw t0, 12(s0)
    sw t0, 0(s3)
    sw zero, 32(s0)
    sw zero, 36(s0)
    j .Ldone
.Lhandled:
    li a0, -1
    j .Ldone
.Lignore:
    li a0, 0
.Ldone:
    ld ra, 16(sp)
    ld s0, 24(sp)
    ld s1, 32(sp)
    ld s2, 40(sp)
    ld s3, 48(sp)
    ld s4, 56(sp)
    ld s5, 64(sp)
    addi sp, sp, 80
    ret
endfunc aui_menu
