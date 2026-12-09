/* One section per export so consumers can drop unused functions from archives.
 * Leaf and non-leaf functions provide their own ABI-specific save/restore. */
.section .note.GNU-stack,"",@progbits
.macro function name
    .section .text.\name,"ax",@progbits
    .p2align 2
    .globl \name
    .type \name, @function
\name:
.endm
.macro endfunc name
    .size \name, .-\name
.endm
