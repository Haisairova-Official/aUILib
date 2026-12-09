/* s0 field, s1 event, s2 view, s3 edit, s4 composition.
 * s5 preedit length / command, s6..7 selection bounds, s8 display bytes.
 * Stack 0..39 stores either a Change or a Geometry and a Rect. */
#include "../abi.inc"
.macro geometry
    ld a0, 0(s2)
    lw a1, 24(s2)
    mv a2, sp
    call aui_text_geometry
.endm
.macro no_overlap owner, cap
    ld t0, 0(\owner)
    bltu t0, a4, 1f
    sub t0, t0, a4
    bleu t0, s8, .Lno
    j 2f
1:  sub t0, a4, t0
    lw t1, \cap(\owner)
    bltu t0, t1, .Lno
2:
.endm

function aui_field
    addi sp, sp, -128
    sd s0, 48(sp)
    sd s1, 56(sp)
    sd s2, 64(sp)
    sd s3, 72(sp)
    sd s4, 80(sp)
    sd s5, 88(sp)
    sd s6, 96(sp)
    sd s7, 104(sp)
    sd s8, 112(sp)
    sd ra, 120(sp)
    beqz a0, .Lno
    beqz a1, .Lno
    mv s0, a0
    mv s1, a1
    mv s2, a2
    ld s3, 0(s0)
    ld s4, 8(s0)
    beqz s3, .Lno
    beqz s4, .Lno
    lw a3, 16(s4)
    blez a3, .Lno
    ld a3, 0(s3)
    beqz a3, .Lno
    lw a4, 8(s3)
    blez a4, .Lno
    lw s8, 12(s3)
    bgeu s8, a4, .Lno
    add a3, a3, s8
    lbu a4, 0(a3)
    bnez a4, .Lno
    lw s6, 16(s3)
    lw s7, 20(s3)
    bleu s6, s7, 1f
    mv a3, s6
    mv s6, s7
    mv s7, a3
1:  bgtu s7, s8, .Lno
    ld a3, 0(s4)
    beqz a3, .Lno
    lw a4, 20(s4)
    blez a4, .Lno
    lw s5, 24(s4)
    bgeu s5, a4, .Lno
    add a3, a3, s5
    lbu a4, 0(a3)
    bnez a4, .Lno
    beqz s5, 2f
    lw a3, 28(s4)
    lw a4, 32(s4)
    and a5, a3, a4
    li a6, -1
    beq a5, a6, 1f
    bgtu a3, s5, .Lno
    bgtu a4, s5, .Lno
1:  subw s8, s8, s7
    addw s8, s8, s6
    addw s8, s8, s5
    bltz s8, .Lno
2:  lw a0, 0(s1)
    li t0, 1
    beq a0, t0, .Lfocus
    li t0, 2
    beq a0, t0, .Lblur
    li t0, 5
    beq a0, t0, .Lrelease
    li t0, 8
    beq a0, t0, .Ldescription
    li t0, 6
    beq a0, t0, .Lkey
    li t0, 7
    beq a0, t0, .Lchange
    lw a1, 24(s0)
    lw a2, 28(s0)
    addiw a1, a1, -1
    addiw a2, a2, -1
    li t0, 16384
    bgeu a1, t0, .Lno
    bgeu a2, t0, .Lno
    li t0, 9
    beq a0, t0, .Ldescription
    li t0, 3
    beq a0, t0, .Ldown
    li t0, 4
    bne a0, t0, .Lno
    lw a3, 32(s0)
    lw a4, 36(s0)
    beqz a3, .Lno
    beqz a4, .Lno
    j .Lhit
.Ldown:
    lw a3, 4(s1)
    lw a4, 8(s1)
    lw a5, 16(s0)
    lw a6, 20(s0)
    subw a3, a3, a5
    subw a4, a4, a6
    bgtu a3, a1, .Lblur
    bgtu a4, a2, .Lblur
.Lhit:
    beqz s2, .Lno
    ld a3, 0(s2)
    beqz a3, .Lno
    lw a4, 24(s2)
    blez a4, .Lno
    lw a2, 12(a3)
    lw a1, 4(s1)
    li a4, 65536
    ble a1, a4, 1f
    mv a1, a4
1:  neg a4, a4
    bge a1, a4, 2f
    mv a1, a4
2:  lw a3, 16(s0)
    lw a4, 24(s3)
    subw a1, a1, a3
    addw a1, a1, a4
    li a0, 2
    sw a0, 0(sp)
    sw a1, 4(sp)
    sw a2, 8(sp)
    geometry
    bgtu a0, s8, .Lno
    beqz s5, 2f
    bleu a0, s6, 2f
    addw a3, s6, s5
    bgeu a0, a3, 1f
    mv a0, s6
    j 2f
1:  subw a0, a0, a3
    addw a0, a0, s7
2:  lw a1, 0(s1)
    li t0, 4
    beq a1, t0, .Lextend
.Lshift:
    mv a1, a0
    lw a2, 16(s1)
    andi a2, a2, 1
    beqz a2, .Lselect
.Lextend:
    lw a1, 20(s3)
.Lselect:
    sw a0, 32(sp)
    sw a1, 36(sp)
    li s5, 3
    j .Llocal
.Lblur:
    lw a0, 32(s0)
    beqz a0, .Lno
.Lcancel:
    li s5, 4
.Llocal:
    ld a0, 8(s4)
    sd a0, 8(sp)
    lw a0, 16(s4)
    sw a0, 16(sp)
    sw s5, 20(sp)
    mv a2, sp
    j .Lsubmit
.Lchange:
    lw a0, 32(s0)
    beqz a0, .Lno
    ld a2, 24(s1)
    beqz a2, .Lno
    lw s5, 20(a2)
.Lsubmit:
    mv a0, s3
    mv a1, s4
    call aui_transaction
    li t0, 1
    bne a0, t0, .Ldone
    lw a1, 0(s1)
    li t0, 3
    li t1, 4
    bne a1, t0, 1f
    beq s5, t1, .Lunfocus
    j .Lcapture
1:  beq a1, t1, .Lcapture
    li t0, 2
    beq a1, t0, .Lunfocus
    beq s5, t0, .Lmutated
    li t0, 5
    beq s5, t0, .Lmutated
    j .Lrelease
.Lcapture:
    li a0, 1
    sw a0, 36(s0)
.Lfocus:
    li a0, 1
    sw a0, 32(s0)
    j .Ldone
.Lunfocus:
    sw zero, 32(s0)
.Lrelease:
    sw zero, 36(s0)
    j .Lok
.Lmutated:
    sw zero, 36(s0)
    li a0, 2
    j .Ldone

.Lkey:
    lw a0, 32(s0)
    beqz a0, .Lno
    lw a0, 12(s1)
    lw a1, 16(s1)
    li t0, 27
    beq a0, t0, .Lcancel
    bnez s5, .Lno
    andi t0, a1, 2
    beqz t0, .Lcommand
    ori a0, a0, 32
    li t0, 'a'
    beq a0, t0, .Lall
    li t0, 'v'
    beq a0, t0, .Lpaste
    li t0, 'y'
    beq a0, t0, .Lredo
    li t0, 'z'
    beq a0, t0, .Lundo
    beq s6, s7, .Lno
    li t0, 'c'
    beq a0, t0, .Lcopy
    li t0, 'x'
    bne a0, t0, .Lno
    li a0, 4
    j .Ldone
.Lcopy:
    li a0, 3
    j .Ldone
.Lpaste:
    li a0, 5
    j .Ldone
.Lundo:
    andi t0, a1, 1
    bnez t0, .Lredo
    li a0, 6
    j .Ldone
.Lredo:
    li a0, 7
    j .Ldone
.Lall:
    li a0, 7
.Lcommand:
    addiw a2, a0, -1
    li t0, 6
    bgtu a2, t0, .Lno
    ld a2, 8(s4)
    li t0, -1
    beq a2, t0, .Lno
    mv s5, a0
    beqz s2, .Lscalar
    ld a2, 0(s2)
    beqz a2, .Lscalar
    lw a3, 24(s2)
    blez a3, .Lscalar
    li t0, 7
    beq s5, t0, .Lscalar
    addiw a4, s5, -3
    li t0, 2
    bltu a4, t0, .Lscalar
    beq s6, s7, 1f
    bgtu s5, t0, .Lscalar
    andi a1, a1, 1
    beqz a1, .Lscalar
1:  lw a4, 16(s3)
    andi a7, s5, 1
    mv a0, s8
    beqz a7, 2f
    li a0, 0
2:  li a5, 0
3:  add t0, a2, a5
    lw a6, 0(t0)
    bgtu a6, s8, .Lno
    beqz a7, 4f
    bgeu a6, a4, 5f
    bleu a6, a0, 5f
    mv a0, a6
    j 5f
4:  bleu a6, a4, 5f
    bgeu a6, a0, 5f
    mv a0, a6
5:  addi a5, a5, 4
    li t0, 8
    bltu a5, t0, 3b
    addi a2, a2, 24
    addiw a3, a3, -1
    bnez a3, 2b
    li t0, 2
    bleu s5, t0, .Lshift
    subw a0, a0, a4
    beqz a0, .Lok
    sw zero, 24(sp)
    sw zero, 28(sp)
    bgez a0, 1f
    negw a0, a0
    sw a0, 24(sp)
    j 2f
1:  sw a0, 28(sp)
2:  ld a0, 0(s4)
    sd a0, 0(sp)
    li s5, 2
    j .Llocal
.Lscalar:
    mv a0, s3
    mv a1, s5
    lw a2, 16(s1)
    andi a2, a2, 1
    call aui_edit_key
    ld a0, 8(s4)
    addi a0, a0, 1
    sd a0, 8(s4)
    lw a0, 12(s3)
    bne a0, s8, .Lmutated
    j .Lrelease

.Ldescription:
    beqz s2, .Lno
    sw s8, 36(s2)
    lw a3, 32(s0)
    bnez s5, 1f
    lw a1, 16(s3)
    lw a2, 20(s3)
    li a4, -1
    sw a4, 68(s2)
    sw a4, 72(s2)
    j 3f
1:  addw a4, s6, s5
    sw s6, 68(s2)
    sw a4, 72(s2)
    lw a1, 28(s4)
    lw a2, 32(s4)
    bgez a1, 2f
    li a1, 0
    li a2, 0
    li a3, 0
2:  addw a1, a1, s6
    addw a2, a2, s6
3:  sw a1, 60(s2)
    sw a2, 64(s2)
    sw a3, 76(s2)
    lw a0, 0(s1)
    li t0, 9
    beq a0, t0, .Llayout
    ld a4, 16(s2)
    lw a5, 32(s2)
    bnez a4, 4f
    bnez a5, .Lno
    j .Lok
4:  ble a5, s8, .Lno
    no_overlap s3, 8
    no_overlap s4, 20
    ld a5, 0(s3)
    mv a6, s8
    beqz s5, 7f
    mv a6, s6
    beqz a6, 5f
1:  lbu a7, 0(a5)
    sb a7, 0(a4)
    addi a5, a5, 1
    addi a4, a4, 1
    addiw a6, a6, -1
    bnez a6, 1b
5:  ld a5, 0(s4)
6:  lbu a7, 0(a5)
    sb a7, 0(a4)
    addi a5, a5, 1
    addi a4, a4, 1
    addiw s5, s5, -1
    bnez s5, 6b
    ld a5, 0(s3)
    add a5, a5, s7
    lw a6, 12(s3)
    subw a6, a6, s7
7:  lbu a7, 0(a5)
    sb a7, 0(a4)
    addi a5, a5, 1
    addi a4, a4, 1
    addiw a6, a6, -1
    bgez a6, 7b
    j .Lok

.Llayout:
    li a0, 3
    lw a2, 20(s1)
    li a3, 1
    addi a4, s2, 40
    sw a0, 0(sp)
    sw a1, 4(sp)
    sw a2, 8(sp)
    sw a3, 12(sp)
    sd a4, 16(sp)
    geometry
    li t0, 1
    bne a0, t0, .Lno
    li a0, 4
    lw a1, 60(s2)
    lw a2, 64(s2)
    lw a3, 28(s2)
    ld a4, 8(s2)
    sw a0, 0(sp)
    sw a1, 4(sp)
    sw a2, 8(sp)
    sw a3, 12(sp)
    sd a4, 16(sp)
    geometry
    bltz a0, .Lno
    sw a0, 56(s2)
    lw a1, 28(s2)
    mv s5, a0
    ble a0, a1, 1f
    mv s5, a1
1:  li a0, 1
    sw a0, 0(sp)
    sw a0, 12(sp)
    addi a1, sp, 24
    sd a1, 16(sp)
    geometry
    lw a1, 24(sp)
    lw a2, 32(sp)
    addw a1, a1, a2
    lw a2, 24(s0)
    subw a1, a1, a2
    addiw a1, a1, 1
    bgez a1, 2f
    li a1, 0
2:  lw a3, 24(s3)
    ble a1, a3, 3f
    mv a1, a3
3:  sw a1, 24(s3)
    lw a1, 40(s2)
    mv a0, s3
    call aui_edit_reveal
    addi a0, s2, 40
    ld a1, 8(s2)
.Lrect:
    lw a2, 0(a0)
    lw a3, 24(s3)
    subw a2, a2, a3
    mv a4, s0
    mv a5, a0
.Laxis:
    lw a6, 24(a4)
    lw a7, 8(a5)
    addw a7, a2, a7
    ble a7, a6, 1f
    mv a7, a6
1:  bgez a2, 2f
    li a2, 0
2:  ble a2, a6, 3f
    mv a2, a6
3:  subw a7, a7, a2
    bgez a7, 4f
    li a7, 0
4:  lw t0, 16(a4)
    addw a2, a2, t0
    sw a2, 0(a5)
    sw a7, 8(a5)
    bne a4, s0, 5f
    addi a4, a4, 4
    addi a5, a5, 4
    lw a2, 0(a5)
    j .Laxis
5:  beqz s5, .Lok
    addiw s5, s5, -1
    mv a0, a1
    addi a1, a1, 16
    j .Lrect
.Lno:
    li a0, 0
    j .Ldone
.Lok:
    li a0, 1
.Ldone:
    ld s0, 48(sp)
    ld s1, 56(sp)
    ld s2, 64(sp)
    ld s3, 72(sp)
    ld s4, 80(sp)
    ld s5, 88(sp)
    ld s6, 96(sp)
    ld s7, 104(sp)
    ld s8, 112(sp)
    ld ra, 120(sp)
    addi sp, sp, 128
    ret
endfunc aui_field
