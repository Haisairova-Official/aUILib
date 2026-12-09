#include "../abi.inc"
function aui_semantic_snapshot
    beqz a0, .Lbad
    beqz a1, .Lbad
    lw t0, 0(a0)
    blez t0, .Lbad
    lw t0, 8(a0)
    addiw t0, t0, -1
    li t1, 7
    bgtu t0, t1, .Lbad
    .irp off,0,8,16,24,32
        ld t0, \off(a0)
        sd t0, \off(a1)
    .endr
    lw t0, 12(a0)
    andi t0, t0, 1
    bnez t0, .Lprivate
    .irp off,40,48,56
        ld t0, \off(a0)
        sd t0, \off(a1)
    .endr
    j .Lok
.Lprivate:
    sd zero, 40(a1)
    lw t0, 48(a0)
    sw t0, 48(a1)
    li t0, -1
    sw t0, 52(a1)
    sw t0, 56(a1)
    sw zero, 60(a1)
.Lok:
    li a0, 1
    ret
.Lbad:
    li a0, 0
    ret
endfunc aui_semantic_snapshot
