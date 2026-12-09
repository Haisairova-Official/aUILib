/* Caller-owned wait sources, no dynamic memory. One Linux pollfd batch
 * covers display input, write backpressure, repeat, transfer and host fds. */
#include "../abi.inc"
#include "../../../platform/wlstate.inc"

function aui_wait_now
#ifdef AUI_HAS_WAIT
    tail aui_now_ms
#else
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
#endif
endfunc aui_wait_now

function aui_wait
    beqz a0, .Linvalid
    addiw t0, a1, -1
    li t1, 16
    bgeu t0, t1, .Linvalid
    addi sp, sp, -1216
    sd s0, 1152(sp)
    sd s1, 1160(sp)
    sd s2, 1168(sp)
    sd s3, 1176(sp)
    sd s4, 1184(sp)
    sd s5, 1192(sp)
    sd ra, 1200(sp)
    mv s0, a0
    slli t0, a1, 5
    add s1, a0, t0
    li s2, -1
    bltz a2, .Lretry
    mv s2, a2
    call aui_wait_now
    add s2, s2, a0
.Lretry:
    mv s3, s2
    mv s4, s0
.Lpending:
    sw zero, 24(s4)
    ld a0, 0(s4)
    beqz a0, 1f
    ld a0, DISPLAY(a0)
    call wl_display_dispatch_pending
    bltz a0, .Lerr
1:  addi s4, s4, 32
    bltu s4, s1, .Lpending
    mv a0, sp
    li a1, -1
    li a2, 1152
    call memset
    mv s4, s0
    mv s5, sp
.Lsource:
    ld t0, 8(s4)
    beqz t0, 1f
    bgeu t0, s3, 1f
    mv s3, t0
1:  ld a0, 0(s4)
    bnez a0, .Lwindow
    lw t0, 16(s4)
    lw t1, 20(s4)
    li t2, -1
    blt t0, t2, .Lerr
    andi t2, t1, -6
    bnez t2, .Lerr
    sw t0, 0(s5)
    sw t1, 4(s5)
    j .Lnext
.Lwindow:
    ld a0, DISPLAY(a0)
    call wl_display_get_fd
    bltz a0, .Lerr
    sw a0, 0(s5)
    li t0, 1
    sw t0, 4(s5)
    ld a0, 0(s4)
    ld a0, DISPLAY(a0)
    call wl_display_flush
    bgez a0, 1f
    call __errno_location
    lw t0, 0(a0)
    li t1, 11
    bne t0, t1, .Lerr
    li t0, 5
    sh t0, 4(s5)
1:  ld a0, 0(s4)
    lw t0, HEAD(a0)
    lw t1, TAIL(a0)
    bne t0, t1, 2f
    lw t0, CLOSED(a0)
    beqz t0, 3f
2:  li t0, 131072
    sw t0, 24(s4)
    li s3, 0
3:
#ifdef AUI_HAS_WAIT
    li t0, WAIT_BASE
    add a0, a0, t0
    addi t1, s5, 8
    addi t2, t1, WAIT_N*8
.Lslot:
    ld t0, 0(a0)
    beqz t0, 4f
    ld t0, 24(a0)
    sd t0, 0(t1)
    ld t0, 16(a0)
    beqz t0, 4f
    bgeu t0, s3, 4f
    mv s3, t0
4:  addi a0, a0, 32
    addi t1, t1, 8
    bltu t1, t2, .Lslot
#endif
.Lnext:
    addi s4, s4, 32
    addi s5, s5, 72
    bltu s4, s1, .Lsource
    call aui_wait_now
    li a2, -1
    beq s3, a2, 1f
    li a2, 0
    bgeu a0, s3, 1f
    sub t0, s3, a0
    li a2, 0x7fffffff
    bgeu t0, a2, 1f
    mv a2, t0
1:  mv a0, sp
    sub a1, s5, sp
    srli a1, a1, 3
    call poll
    bgez a0, .Lready
    call __errno_location
    lw t0, 0(a0)
    li t1, 4
    beq t0, t1, .Lretry
    j .Lerr
.Lready:
    call aui_wait_now
    mv s3, a0
    mv s4, s0
    mv s5, sp
    li a0, 0
.Lcollect:
    lw a2, 24(s4)
    ld a1, 0(s4)
    lhu t0, 6(s5)
    bnez a1, .Lcheck
    mv a2, t0
    j .Ltimer
.Lcheck:
    bnez t0, .Lmark
#ifdef AUI_HAS_WAIT
    li t0, WAIT_BASE
    add a1, a1, t0
    addi t1, s5, 14
    addi t2, t1, WAIT_N*8
.Lcheckslot:
    lhu t0, 0(t1)
    bnez t0, .Lmark
    ld t0, 0(a1)
    beqz t0, 1f
    ld t0, 16(a1)
    beqz t0, 1f
    bgeu s3, t0, .Lmark
1:  addi a1, a1, 32
    addi t1, t1, 8
    bltu t1, t2, .Lcheckslot
#endif
    j .Ltimer
.Lmark:
    li t0, 131072
    or a2, a2, t0
.Ltimer:
    ld t0, 8(s4)
    beqz t0, 1f
    bltu s3, t0, 1f
    li t0, 65536
    or a2, a2, t0
1:  sw a2, 24(s4)
    snez t0, a2
    add a0, a0, t0
    addi s4, s4, 32
    addi s5, s5, 72
    bltu s4, s1, .Lcollect
    bnez a0, .Lend
    bltu s3, s2, .Lretry
    j .Lend
.Lerr:
    li a0, -1
.Lend:
    ld s0, 1152(sp)
    ld s1, 1160(sp)
    ld s2, 1168(sp)
    ld s3, 1176(sp)
    ld s4, 1184(sp)
    ld s5, 1192(sp)
    ld ra, 1200(sp)
    addi sp, sp, 1216
    ret
.Linvalid:
    li a0, -1
    ret
endfunc aui_wait
