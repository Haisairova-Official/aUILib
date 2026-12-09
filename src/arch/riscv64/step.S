/* LP64D: signed int parameters arrive sign extended to XLEN. */
.text
.p2align 2
.globl aui_step
.type aui_step, @function
aui_step:
    bgt a1, a2, .Lsame
    lw t0, 0(a0)
    add t1, t0, a3
    bge t1, a1, 1f
    mv t1, a1
1:  ble t1, a2, 2f
    mv t1, a2
2:  beq t1, t0, .Lsame
    sw t1, 0(a0)
    li a0, 1
    ret
.Lsame:
    li a0, 0
    ret
.size aui_step, .-aui_step
.section .note.GNU-stack,"",@progbits
