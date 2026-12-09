/* Apple ARM64 uses external underscores and one text section per object.
 * Keep x18 reserved on both ABIs. */
#ifdef __APPLE__
.macro function name
    .text
    .p2align 2
    .globl _\name
_\name:
.endm
.macro endfunc name
.endm
.macro aui_call name
    bl _\name
.endm
.macro aui_tail name
    b _\name
.endm
#else
/* One section per export so consumers can drop unused functions from archives.
 * Leaf and non-leaf functions provide their own ABI-specific save/restore. */
.section .note.GNU-stack,"",%progbits
.macro function name
    .section .text.\name,"ax",%progbits
    .p2align 2
    .globl \name
    .type \name, %function
\name:
.endm
.macro endfunc name
    .size \name, .-\name
.endm

.macro aui_call name
    bl \name
.endm
.macro aui_tail name
    b \name
.endm
#endif
