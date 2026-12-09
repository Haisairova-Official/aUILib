/* Test only. Capture both Objective-C integer and HFA lanes before the
 * fixture inspects them. Poison volatile registers on return. */
.text
.global mock_dispatch
.type mock_dispatch, %function
mock_dispatch:
    stp x29, x30, [sp, -96]!
    mov x29, sp
    stp x0, x1, [sp, 16]
    stp x2, x3, [sp, 32]
    stp x4, x5, [sp, 48]
    stp d0, d1, [sp, 64]
    stp d2, d3, [sp, 80]
    add x0, sp, 16
    bl mock_send
    ldp x0, x1, [sp, 16]
    ldp d0, d1, [sp, 64]
    ldp d2, d3, [sp, 80]
    mov x2, -1
    mov x3, -1
    mov x4, -1
    mov x5, -1
    ldp x29, x30, [sp], 96
    ret
.size mock_dispatch, .-mock_dispatch
.section .note.GNU-stack,"",%progbits
