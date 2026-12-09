/* JNI jboolean only defines the low byte. Exercise the native-bridge case
 * where the return register also contains unrelated high bits. Test only. */
.section .note.GNU-stack,"",%progbits
.text
.macro dirty_result name
    .globl dirty_\name
    .type dirty_\name, %function
dirty_\name:
    stp x29, x30, [sp, -16]!
    mov x29, sp
    bl mock_\name
    orr w0, w0, 0xffffff00
    ldp x29, x30, [sp], 16
    ret
    .size dirty_\name, .-dirty_\name
.endm
dirty_result pending
dirty_result boolean
