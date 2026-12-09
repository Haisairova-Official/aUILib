/* Nonblocking IO. Slot 0 is reserved for repeat, slots 1..7 belong
 * to data transfers. Reader header = length, pages:u16, kind:u16.
 * Sender header = length, offset. Completion hands off a zero-extended
 * uint64 length and a NUL-terminated UTF-8 payload. */
.text
.hidden aui_now_ms
.hidden aui_utf8_length
internal aui_io_send
    mov w4, 0
    b .LtxQueue
internal aui_io_read
    mov w4, w2
    mov x2, xzr
    mov w3, 4097
    cbnz w4, .LtxQueue
    mov w3, -1
.LtxQueue:
    data_save
    mov w20, w1                    /* fd */
    mov x21, x2                    /* sender bytes */
    mov w22, w3                    /* byte count, including reader lookahead */
    mov w23, w4                    /* event kind, or zero for writer */
    mov w24, -1
    cbz x19, .LtxReject
    tbnz w20, 31, .LtxReject
    tbnz w22, 31, .LtxReject
    cbz w23, 1f
    cmp w23, 13
    b.eq 2f
    cmp w23, 17
    b.ne .LtxReject
    b 2f
1:  cbz w22, 2f
    cbz x21, .LtxReject
    mov w24, -3
    cmp w22, 1048576
    b.hi .LtxReject
2:  add x25, x19, 4096
    add x25, x25, WAIT_BASE+32-4096
    add x1, x25, 32*(WAIT_N-1)
3:  ldr x0, [x25]
    cbz x0, 4f
    add x25, x25, 32
    cmp x25, x1
    b.lo 3b
    mov w24, -5
    b .LtxReject
4:  mov w24, -2
    mov w0, w20
    mov w1, 3
    bl fcntl
    tbnz w0, 31, .LtxReject
    orr w2, w0, 2048
    mov w0, w20
    mov w1, 4
    bl fcntl
    tbnz w0, 31, .LtxReject
    add w0, w22, 8
    bl malloc
    cbz x0, .LtxReject
    str x0, [x25, 8]
    str w20, [x25, 24]
    str xzr, [x0]
    cbz w23, 5f
    mov w1, 1
    strh w1, [x0, 4]
    strh w23, [x0, 6]
    str w1, [x25, 28]
    b 6f
5:  mov w1, 4
    str w1, [x25, 28]
    str w22, [x0]
    cbz w22, 6f
    add x0, x0, 8
    mov x1, x21
    mov w2, w22
    bl memcpy
6:  bl aui_now_ms
    mov w1, 5000
    add x0, x0, x1
    str x0, [x25, 16]
    data_addr x1, .LtxStep
    str x1, [x25]
    mov w0, 0
    b .LtxQueued
.LtxReject:
    mov w0, w20
    bl close
    mov w0, w24
.LtxQueued:
    data_done

.LtxDrop:
    stp x19, x30, [sp, -16]!
    ldr x19, [x0, 8]
    ldr w1, [x0, 24]
    stp xzr, xzr, [x0]
    stp xzr, xzr, [x0, 16]
    mov w0, w1
    bl close
    mov x0, x19
    ldp x19, x30, [sp], 16
    b free

/* (window, packet, revents, slot). One syscall worth of IO per wakeup. */
.LtxStep:
    data_save
    mov x20, x1
    mov x21, x3
    mov w22, -4
    cbz w2, .LtxFinished
    mov w22, -2
    mov w0, 0x28
    tst w2, w0
    b.ne .LtxFinished
    ldr w23, [x20]
    ldrh w0, [x21, 28]
    cmp w0, 4
    b.eq .LtxOut
    ldrh w24, [x20, 4]
    lsl w24, w24, 12
    sub w2, w24, w23
    add w2, w2, 1
    add x1, x20, x23
    add x1, x1, 8
    ldr w0, [x21, 24]
    bl read
    tbnz x0, 63, .LtxReadError
    cbz x0, .LtxEOF
    add w23, w23, w0
    cmp w23, 1048576
    b.hi .LtxLarge
    str w23, [x20]
    cmp w23, w24
    b.ls .LtxYield
    mov x0, x20
    lsl w1, w24, 1
    add w1, w1, 9
    bl realloc
    cbz x0, .LtxFinished
    str x0, [x21, 8]
    ldrh w1, [x0, 4]
    lsl w1, w1, 1
    strh w1, [x0, 4]
    b .LtxYield
.LtxLarge:
    mov w22, -3
    b .LtxFinished
.LtxReadError:
    bl __errno_location
    ldr w1, [x0]
    cmp w1, 11
    b.eq .LtxYield
    cmp w1, 4
    b.eq .LtxYield
    b .LtxFinished
.LtxEOF:
    add x0, x20, 8
    strb wzr, [x0, x23]
    bl aui_utf8_length
    mov w22, -1
    cmp w0, w23
    b.ne .LtxFinished
    b .LtxSuccess

.LtxOut:
    ldr w24, [x20, 4]
    subs w23, w23, w24
    b.eq .LtxSuccess
    /* Linux AArch64, kernel sigset_t is 8 bytes. Preserve both the
     * caller's signal mask and any SIGPIPE pending before our write. */
    mov x0, 4096
    str x0, [sp]
    mov w8, 135                    /* rt_sigprocmask(SIG_BLOCK) */
    mov w0, 0
    mov x1, sp
    add x2, sp, 8
    mov w3, 8
    svc 0
    tbnz x0, 63, .LtxFinished
    mov w8, 136                    /* rt_sigpending */
    add x0, sp, 16
    mov w1, 8
    svc 0
    mov x25, -5
    tbnz x0, 63, .LtxRestore
    mov w8, 64                     /* write */
    ldr w0, [x21, 24]
    add x1, x20, x24
    add x1, x1, 8
    mov w2, w23
    svc 0
    mov x25, x0
    cmn x0, 32
    b.ne .LtxRestore
    ldr x0, [sp, 16]
    tbnz x0, 12, .LtxRestore
    stp xzr, xzr, [sp, 32]
1:  mov w8, 137                    /* rt_sigtimedwait with zero timeout */
    mov x0, sp
    mov x1, xzr
    add x2, sp, 32
    mov w3, 8
    svc 0
    cmn x0, 4
    b.eq 1b
.LtxRestore:
    mov w8, 135
    mov w0, 2
    add x1, sp, 8
    mov x2, xzr
    mov w3, 8
    svc 0
    cmn x25, 11
    b.eq .LtxYield
    cmn x25, 4
    b.eq .LtxYield
    cmp x25, 0
    b.le .LtxFinished
    add w24, w24, w25
    str w24, [x20, 4]
    cmp w25, w23
    b.ne .LtxYield
.LtxSuccess:
    mov w22, 1
.LtxFinished:
    mov x0, x21
    ldrh w1, [x21, 28]
    cmp w1, 4
    b.eq .LtxSent
    ldrh w24, [x20, 6]
    mov x23, xzr
    tbnz w22, 31, 1f
    str wzr, [x20, 4]
    str xzr, [x21, 8]
    mov x23, x20
1:  bl .LtxDrop
    mov x0, x19
    mov w1, w24
    mov w2, w22
    mov x3, x23
    bl aui_data_received
    b .LtxYield
.LtxSent:
    bl .LtxDrop
    mov x0, x19
    mov w1, w22
    bl aui_data_sent
.LtxYield:
    data_done

internal aui_io_dispose
    mov w1, 0
    b .LtxReap
internal aui_io_cancel
    cbnz w1, .LtxReap
    ret
.LtxReap:
    data_save
    mov w20, w1
    add x21, x19, 4096
    add x21, x21, WAIT_BASE+32-4096
    add x22, x21, 32*(WAIT_N-1)
    data_addr x23, .LtxStep
1:  ldr x0, [x21]
    cmp x0, x23
    b.ne 3f
    cbz w20, 2f
    ldrh w1, [x21, 28]
    cmp w1, 1
    b.ne 3f
    ldr x0, [x21, 8]
    ldrh w1, [x0, 6]
    cmp w1, w20
    b.ne 3f
2:  mov x0, x21
    bl .LtxDrop
3:  add x21, x21, 32
    cmp x21, x22
    b.lo 1b
    data_done
