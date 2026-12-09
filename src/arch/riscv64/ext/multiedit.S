#include "../abi.inc"
/* s0 model, s1 event, s2 editor, s3 composition, s4 change, s5 kind.
 * 0..39(sp) hold a Geometry and a caret or a SELECT transaction. */
.macro multi_geom
    ld a0, 24(s0)
    lw a1, 40(s0)
    mv a2, sp
    call aui_text_geometry
.endm
.macro multi_history
    ld a0, 16(s0)
    mv a1, s2
    mv a2, s3
    call aui_history
.endm
.macro multi_tx
    mv a0, s2
    mv a1, s3
    mv a2, s4
    call aui_transaction
.endm

function aui_multi_edit
    addi sp, sp, -96
    sd s0, 40(sp)
    sd s1, 48(sp)
    sd s2, 56(sp)
    sd s3, 64(sp)
    sd s4, 72(sp)
    sd s5, 80(sp)
    sd ra, 88(sp)
    beqz a0, .Lreject
    beqz a1, .Lreject
    mv s0, a0
    mv s1, a1
    lw s5, 0(s1)
    li t0, 1
    bne s5, t0, .Ldispatch
    ld a0, 24(s0)
    lw a1, 40(s0)
    ld a2, 32(s0)
    addi a3, s0, 44
    call aui_soft_wrap
    j .Ldone
.Ldispatch:
    ld s2, 0(s0)
    ld s3, 8(s0)
    beqz s2, .Lreject
    beqz s3, .Lreject
    li t0, 2
    beq s5, t0, .Lchange
    bltu s5, t0, .Lreject
    li t0, 4
    bgtu s5, t0, .Lview
    mv a3, s5
    multi_history
    j .Ldone

.Lchange:
    ld s4, 32(s1)
    beqz s4, .Lreject
    lw t1, 20(s4)
    li t0, 5
    beq t1, t0, .Lpaste
    li t0, 2
    beq t1, t0, .Lbegin
    multi_tx
    j .Ldone
.Lpaste:
    lw t0, 16(s3)
    lw t1, 16(s4)
    bne t0, t1, .Lstale
    ld t0, 8(s3)
    ld t1, 8(s4)
    bne t0, t1, .Lstale
    lw t1, 24(s3)
    bnez t1, .Lstale
    li t1, -1
    beq t0, t1, .Lreject
    ld t0, 24(s4)
    bnez t0, .Lreject
    lw t0, 12(s2)
    lw t1, 16(s2)
    bgtu t1, t0, .Lreject
    lw t1, 20(s2)
    bgtu t1, t0, .Lreject
    ld t0, 0(s4)
    ld t1, 0(s2)
    sub t0, t0, t1
    lwu t1, 8(s2)
    bltu t0, t1, .Lreject
.Lbegin:
    li a3, 1
    multi_history
    beqz a0, .Ldone
    lw t1, 20(s4)
    li t0, 5
    beq t1, t0, .Llines
    multi_tx
    j .Lend
.Llines:
    mv a0, s2
    ld a1, 0(s4)
    call aui_edit_insert_lines
    beqz a0, .Lend
    ld t0, 8(s3)
    addi t0, t0, 1
    sd t0, 8(s3)
    sw zero, 28(s3)
    sw zero, 32(s3)
.Lend:
    mv s5, a0
    li a3, 2
    multi_history
    mv a0, s5
    j .Ldone

.Lview:
    li t0, 9
    bgtu s5, t0, .Lreject
    lw t0, 20(s1)
    sw t0, 12(sp)
    ld t0, 24(s1)
    sd t0, 16(sp)
    lw t0, 16(s2)
    lw t1, 20(s2)
    sw t0, 4(sp)
    sw t1, 8(sp)
    li t0, 4
    sw t0, 0(sp)
    li t0, 5
    beq s5, t0, .Lrects
    li t0, 3
    sw t0, 0(sp)
    lw t0, 16(s1)
    sw t0, 8(sp)
    li t0, 6
    beq s5, t0, .Lrects
    lw t0, 24(s3)
    bnez t0, .Lreject
    lw t1, 4(s1)
    lw t2, 8(s1)
    li t0, 7
    beq s5, t0, .Lhit
    li t0, 1
    sw t0, 12(sp)
    addi t0, sp, 24
    sd t0, 16(sp)
    multi_geom
    li t0, 1
    bne a0, t0, .Lreject
    lw t1, 24(sp)
    lw t2, 28(sp)
    li t0, 8
    li t3, -1
    beq s5, t0, 1f
    lw t3, 36(sp)
1:  addw t2, t2, t3
.Lhit:
    sw t1, 4(sp)
    sw t2, 8(sp)
    li t0, 2
    sw t0, 0(sp)
    multi_geom
    bltz a0, .Lreject
    mv s4, sp
    sw a0, 32(sp)
    lw t0, 12(s1)
    beqz t0, 1f
    lw a0, 20(s2)
1:  sw a0, 36(sp)
    ld t0, 8(s3)
    sd t0, 8(sp)
    lw t0, 16(s3)
    sw t0, 16(sp)
    li t0, 3
    sw t0, 20(sp)
    multi_tx
    j .Ldone
.Lrects:
    multi_geom
    j .Ldone
.Lstale:
    li a0, -1
    j .Ldone
.Lreject:
    li a0, 0
.Ldone:
    ld s0, 40(sp)
    ld s1, 48(sp)
    ld s2, 56(sp)
    ld s3, 64(sp)
    ld s4, 72(sp)
    ld s5, 80(sp)
    ld ra, 88(sp)
    addi sp, sp, 96
    ret
endfunc aui_multi_edit
