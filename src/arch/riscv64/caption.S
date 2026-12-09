#include "abi.inc"
function aui_caption_icon
    lw a4, 8(a1)
    lw a5, 12(a1)
    mv a6, a4
    ble a4, a5, 1f
    mv a6, a5
1:  li a7, 8
    blt a6, a7, .Lskip
    addi sp, sp, -80
    sd ra, 16(sp)
    sd s0, 24(sp)
    sd s1, 32(sp)
    sd s2, 40(sp)
    sd s3, 48(sp)
    sd s4, 56(sp)
    sd s5, 64(sp)
    mv s0, a0
    mv s1, a3
    srliw s4, a6, 5
    bnez s4, 1f
    li s4, 1
1:  slliw s2, a6, 2
    addw s2, s2, a6
    srliw s2, s2, 5
    lw a7, 0(a1)
    lw s3, 4(a1)
    srliw a4, a4, 1
    srliw a5, a5, 1
    addw a7, a7, a4
    addw s3, s3, a5
    subw a7, a7, s2
    slliw t0, s2, 1
    sw a7, 0(sp)
    sw s3, 4(sp)
    sw t0, 8(sp)
    sw s4, 12(sp)
    li a4, 1
    beq a2, a4, .Lclose
    li a4, 2
    beq a2, a4, .Lmax
    li a4, 3
    bne a2, a4, .Ldone
    jal .Lstroke
    j .Ldone
.Lmax:
    subw s5, s3, s2
    sw s5, 4(sp)
    jal .Lstroke
    addw a4, s3, s2
    subw a4, a4, s4
    sw a4, 4(sp)
    jal .Lstroke
    slliw s2, s2, 1
    sw s5, 4(sp)
    sw s4, 8(sp)
    sw s2, 12(sp)
    jal .Lstroke
    lw a4, 0(sp)
    subw s2, s2, s4
    addw a4, a4, s2
    sw a4, 0(sp)
    jal .Lstroke
    j .Ldone
.Lclose:
    sw s4, 8(sp)
    negw s5, s2
1:  addw a4, s3, s5
    sw a4, 4(sp)
    jal .Lstroke
    subw a4, s3, s5
    sw a4, 4(sp)
    jal .Lstroke
    lw a4, 0(sp)
    addiw a4, a4, 1
    sw a4, 0(sp)
    addiw s5, s5, 1
    ble s5, s2, 1b
.Ldone:
    ld ra, 16(sp)
    ld s0, 24(sp)
    ld s1, 32(sp)
    ld s2, 40(sp)
    ld s3, 48(sp)
    ld s4, 56(sp)
    ld s5, 64(sp)
    addi sp, sp, 80
.Lskip:
    ret
.Lstroke:
    mv a0, s0
    mv a1, sp
    li a2, 0
    mv a3, s1
    tail aui_round
endfunc aui_caption_icon
