/* Nonblocking transfers in slots 1..7. On a reader the two halfwords
 * after length are capacity in pages and event kind. A sender uses one
 * word for the offset. Slot zero is exclusively for keyboard repeat. */
.text
.hidden aui_now_ms
.hidden aui_utf8_length
internal aui_io_send
    li a4, 0
    j .LtxQueue
internal aui_io_read
    mv a4, a2
    li a2, 0
    li a3, 4097
    bnez a4, .LtxQueue
    li a3, -1
.LtxQueue:
    data_save
    mv s2, a1                     /* descriptor */
    mv s3, a2                     /* sender bytes */
    mv s4, a3                     /* bytes or initial reader capacity + 1 */
    mv s5, a4                     /* event kind, or zero for writer */
    li s6, -1
    beqz s0, .LtxReject
    bltz s2, .LtxReject
    bltz s4, .LtxReject
    beqz s5, 1f
    li t0, 13
    beq s5, t0, 2f
    li t0, 17
    bne s5, t0, .LtxReject
    j 2f
1:  beqz s4, 2f
    beqz s3, .LtxReject
    li s6, -3
    li t0, 1048576
    bgtu s4, t0, .LtxReject
2:  addi s7, s1, WAIT_BASE+32-4096
    addi t1, s7, 32*(WAIT_N-1)
3:  ld t0, 0(s7)
    beqz t0, 4f
    addi s7, s7, 32
    bltu s7, t1, 3b
    li s6, -5
    j .LtxReject
4:  li s6, -2
    mv a0, s2
    li a1, 3
    call fcntl
    bltz a0, .LtxReject
    li a2, 2048
    or a2, a2, a0
    mv a0, s2
    li a1, 4
    call fcntl
    bltz a0, .LtxReject
    addi a0, s4, 8
    call malloc
    beqz a0, .LtxReject
    sd a0, 8(s7)
    sw s2, 24(s7)
    sd zero, 0(a0)
    beqz s5, 5f
    li t0, 1
    sh t0, 4(a0)
    sh s5, 6(a0)
    sw t0, 28(s7)
    j 6f
5:  li t0, 4
    sw t0, 28(s7)
    sw s4, 0(a0)
    beqz s4, 6f
    addi a0, a0, 8
    mv a1, s3
    mv a2, s4
    call memcpy
6:  call aui_now_ms
    li t0, 5000
    add a0, a0, t0
    sd a0, 16(s7)
    lla t0, .LtxStep
    sd t0, 0(s7)
    li a0, 0
    j .LtxQueued
.LtxReject:
    mv a0, s2
    call close
    mv a0, s6
.LtxQueued:
    data_done

.LtxDrop:
    addi sp, sp, -16
    sd ra, 8(sp)
    ld t0, 8(a0)
    sd t0, 0(sp)
    lw t1, 24(a0)
    sd zero, 0(a0)
    sd zero, 8(a0)
    sd zero, 16(a0)
    sd zero, 24(a0)
    mv a0, t1
    call close
    ld a0, 0(sp)
    ld ra, 8(sp)
    addi sp, sp, 16
    tail free

/* (window, packet, revents, slot). One read or write per dispatch. */
.LtxStep:
    data_save
    mv s2, a1
    mv s3, a3
    li s4, -4
    beqz a2, .LtxFinished
    li s4, -2
    andi t0, a2, 0x28
    bnez t0, .LtxFinished
    lw s5, 0(s2)
    lhu t0, 28(s3)
    li t1, 4
    beq t0, t1, .LtxOut
    lhu s6, 4(s2)
    slli s6, s6, 12
    sub a2, s6, s5
    addi a2, a2, 1
    add a1, s2, s5
    addi a1, a1, 8
    lw a0, 24(s3)
    call read
    bltz a0, .LtxReadError
    beqz a0, .LtxEOF
    add s5, s5, a0
    li t0, 1048576
    bgtu s5, t0, .LtxLarge
    sw s5, 0(s2)
    bleu s5, s6, .LtxYield
    mv a0, s2
    slli a1, s6, 1
    addi a1, a1, 9
    call realloc
    beqz a0, .LtxFinished
    sd a0, 8(s3)
    lhu t0, 4(a0)
    slli t0, t0, 1
    sh t0, 4(a0)
    j .LtxYield
.LtxLarge:
    li s4, -3
    j .LtxFinished
.LtxReadError:
    call __errno_location
    lw t0, 0(a0)
    li t1, 11
    beq t0, t1, .LtxYield
    li t1, 4
    beq t0, t1, .LtxYield
    j .LtxFinished
.LtxEOF:
    addi a0, s2, 8
    add t0, a0, s5
    sb zero, 0(t0)
    call aui_utf8_length
    li s4, -1
    bne a0, s5, .LtxFinished
    j .LtxSuccess

.LtxOut:
    lw s6, 4(s2)
    sub s5, s5, s6
    beqz s5, .LtxSuccess
    /* Linux RV64, kernel sigset_t is 8 bytes. Never touch the process
     * disposition or consume a SIGPIPE that predates this write. */
    li t0, 4096
    sd t0, 0(sp)
    li a7, 135                    /* rt_sigprocmask(SIG_BLOCK) */
    li a0, 0
    mv a1, sp
    addi a2, sp, 8
    li a3, 8
    ecall
    bltz a0, .LtxFinished
    li a7, 136                    /* rt_sigpending */
    addi a0, sp, 16
    li a1, 8
    ecall
    li s7, -5
    bltz a0, .LtxRestore
    li a7, 64                     /* write */
    lw a0, 24(s3)
    add a1, s2, s6
    addi a1, a1, 8
    mv a2, s5
    ecall
    mv s7, a0
    li t0, -32
    bne s7, t0, .LtxRestore
    ld t0, 16(sp)
    li t1, 4096
    and t0, t0, t1
    bnez t0, .LtxRestore
    sd zero, 32(sp)
    sd zero, 40(sp)
1:  li a7, 137                    /* rt_sigtimedwait with zero timeout */
    mv a0, sp
    li a1, 0
    addi a2, sp, 32
    li a3, 8
    ecall
    li t0, -4
    beq a0, t0, 1b
.LtxRestore:
    li a7, 135
    li a0, 2
    addi a1, sp, 8
    li a2, 0
    li a3, 8
    ecall
    li t0, -11
    beq s7, t0, .LtxYield
    li t0, -4
    beq s7, t0, .LtxYield
    blez s7, .LtxFinished
    add s6, s6, s7
    sw s6, 4(s2)
    bne s7, s5, .LtxYield
.LtxSuccess:
    li s4, 1
.LtxFinished:
    mv a0, s3
    lhu t0, 28(s3)
    li t1, 4
    beq t0, t1, .LtxSent
    lhu s6, 6(s2)
    li s5, 0
    bltz s4, 1f
    sw zero, 4(s2)
    sd zero, 8(s3)
    mv s5, s2
1:  call .LtxDrop
    mv a0, s0
    mv a1, s6
    mv a2, s4
    mv a3, s5
    call aui_data_received
    j .LtxYield
.LtxSent:
    call .LtxDrop
    mv a0, s0
    mv a1, s4
    call aui_data_sent
.LtxYield:
    data_done

internal aui_io_dispose
    li a1, 0
    j .LtxReap
internal aui_io_cancel
    bnez a1, .LtxReap
    ret
.LtxReap:
    data_save
    mv s2, a1
    addi s3, s1, WAIT_BASE+32-4096
    addi s4, s3, 32*(WAIT_N-1)
    lla s5, .LtxStep
1:  ld t0, 0(s3)
    bne t0, s5, 3f
    beqz s2, 2f
    lhu t0, 28(s3)
    li t1, 1
    bne t0, t1, 3f
    ld t0, 8(s3)
    lhu t1, 6(t0)
    bne t1, s2, 3f
2:  mv a0, s3
    jal ra, .LtxDrop
3:  addi s3, s3, 32
    bltu s3, s4, 1b
    data_done
