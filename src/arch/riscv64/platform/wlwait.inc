/* LP64D Linux. Snapshot each fd and its owner before dispatching Wayland.
 * Callbacks may release or replace other slots while the batch is in flight. */
.text
.p2align 2
internal aui_now_ms
    addi sp, sp, -32
    sd ra, 24(sp)
    li a0, 1
    mv a1, sp
    call clock_gettime
    ld a0, 0(sp)
    ld a1, 8(sp)
    li t0, 1000
    mul a0, a0, t0
    li t0, 1000000
    divu a1, a1, t0
    add a0, a0, a1
    ld ra, 24(sp)
    addi sp, sp, 32
    ret

internal aui_wait_once
    addi sp, sp, -272
    sd s0, 208(sp)
    sd s1, 216(sp)
    sd s2, 224(sp)
    sd s3, 232(sp)
    sd s4, 240(sp)
    sd s5, 248(sp)
    sd ra, 256(sp)
    mv s0, a0
    sext.w s1, a1
    ld a0, 0(s0)
    call wl_display_get_fd
    sw a0, 0(sp)
    call aui_now_ms
    mv s2, a0
    add s3, a0, s1
.Lpoll_prepare:
    li t0, 1
    sw t0, 4(sp)
    ld a0, 0(s0)
    call wl_display_flush
    bgez a0, 1f
    call __errno_location
    lw t0, 0(a0)
    li t1, 11
    bne t0, t1, .Lpoll_lost
    li t0, 5
    sw t0, 4(sp)
1:  li a2, 0x80000000
    bltz s1, 2f
    sub a2, s3, s2
    bgez a2, 2f
    li a2, 0
2:  li s4, WAIT_BASE
    add s4, s0, s4
    mv s5, sp
.Lpoll_slot:
    li t0, -1
    sd t0, 8(s5)
    ld t0, 0(s4)
    sd t0, 80(s5)
    beqz t0, 4f
    ld t0, 8(s4)
    sd t0, 144(s5)
    ld t0, 24(s4)
    sd t0, 8(s5)
    ld t0, 16(s4)
    beqz t0, 4f
    sub t0, t0, s2
    bgez t0, 3f
    li t0, 0
3:  bgeu t0, a2, 4f
    mv a2, t0
4:  addi s4, s4, 32
    addi s5, s5, 8
    addi t0, sp, WAIT_N*8
    bltu s5, t0, .Lpoll_slot
    li t0, 0x80000000
    bne a2, t0, 5f
    li a2, -1
5:  mv a0, sp
    li a1, WAIT_N+1
    call poll
    bgez a0, .Lpoll_ready
    call __errno_location
    lw t0, 0(a0)
    li t1, 4
    bne t0, t1, .Lpoll_lost
    call aui_now_ms
    mv s2, a0
    bltz s1, .Lpoll_prepare
    bltu s2, s3, .Lpoll_prepare
    li a0, 0
    j .Lpoll_end
.Lpoll_ready:
    li s1, 0
    lhu t0, 6(sp)
    andi t1, t0, 1
    beqz t1, 6f
    ld a0, 0(s0)
    call wl_display_dispatch
    bltz a0, .Lpoll_lost
    li s1, 1
    j 7f
6:  andi t0, t0, 0x38
    bnez t0, .Lpoll_lost
7:  lhu t0, 6(sp)
    andi t0, t0, 4
    beqz t0, 8f
    ld a0, 0(s0)
    call wl_display_flush
    bgez a0, 8f
    call __errno_location
    lw t0, 0(a0)
    li t1, 11
    bne t0, t1, .Lpoll_lost
8:  call aui_now_ms
    mv s2, a0
    li s4, WAIT_BASE
    add s4, s0, s4
    mv s5, sp
.Lpoll_fire:
    ld t0, 0(s4)
    beqz t0, .Lpoll_next
    ld t1, 80(s5)
    bne t0, t1, .Lpoll_next
    ld a1, 8(s4)
    ld t1, 144(s5)
    bne a1, t1, .Lpoll_next
    lw t1, 24(s4)
    lw t2, 8(s5)
    bne t1, t2, .Lpoll_next
    lhu a2, 14(s5)
    ld t1, 16(s4)
    beqz t1, 9f
    bltu s2, t1, 9f
    li a2, 0
    j 10f
9:  beqz a2, .Lpoll_next
10: mv a0, s0
    mv a3, s4
    jalr t0
    li s1, 1
.Lpoll_next:
    addi s4, s4, 32
    addi s5, s5, 8
    addi t0, sp, WAIT_N*8
    bltu s5, t0, .Lpoll_fire
    mv a0, s1
    j .Lpoll_end
.Lpoll_lost:
    li a0, -1
.Lpoll_end:
    ld s0, 208(sp)
    ld s1, 216(sp)
    ld s2, 224(sp)
    ld s3, 232(sp)
    ld s4, 240(sp)
    ld s5, 248(sp)
    ld ra, 256(sp)
    addi sp, sp, 272
    ret
