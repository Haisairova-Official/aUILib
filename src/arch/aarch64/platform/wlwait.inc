/* pollfd[1+WAIT_N], callbacks and contexts are private snapshots. Dispatch
 * Wayland first. A released key or a replaced offer cancels old readiness. */
.text
.p2align 2
internal aui_now_ms
    str x30, [sp, -32]!
    mov w0, 1
    add x1, sp, 8
    bl clock_gettime
    ldp x1, x2, [sp, 8]
    mov x3, 0x4240
    movk x3, 15, lsl 16
    udiv x2, x2, x3
    mov x3, 1000
    madd x0, x1, x3, x2
    ldr x30, [sp], 32
    ret

/* int aui_wait_once(window, timeout_ms) */
internal aui_wait_once
    sub sp, sp, 272
    stp x19, x20, [sp, 208]
    stp x21, x22, [sp, 224]
    stp x23, x24, [sp, 240]
    str x30, [sp, 256]
    mov x19, x0
    sxtw x20, w1
    ldr x0, [x19]
    bl wl_display_get_fd
    str w0, [sp]
    bl aui_now_ms
    mov x21, x0
    add x22, x0, x20
.Lpoll_prepare:
    mov w8, 1
    str w8, [sp, 4]
    ldr x0, [x19]
    bl wl_display_flush
    tbz w0, 31, 1f
    bl __errno_location
    ldr w8, [x0]
    cmp w8, 11
    b.ne .Lpoll_lost
    mov w8, 5
    str w8, [sp, 4]
1:  mov x2, 0x80000000
    subs x8, x22, x21
    csel x8, x8, xzr, pl
    cmp x20, 0
    csel x2, x8, x2, ge
    mov x23, WAIT_BASE
    add x23, x19, x23
    mov x24, 0
.Lpoll_slot:
    add x9, sp, x24, lsl 3
    mov x8, -1
    str x8, [x9, 8]
    ldp x8, x10, [x23]
    str x8, [x9, 80]
    cbz x8, 2f
    str x10, [x9, 144]
    ldp x8, x10, [x23, 16]
    str x10, [x9, 8]
    cbz x8, 2f
    subs x8, x8, x21
    csel x8, x8, xzr, pl
    cmp x8, x2
    csel x2, x8, x2, lo
2:  add x23, x23, 32
    add x24, x24, 1
    cmp x24, WAIT_N
    b.lo .Lpoll_slot
    /* Negative timeout with no nearer deadline sleeps indefinitely. */
    tbz x20, 63, 3f
    mov w8, 0x80000000
    cmp w2, w8
    csinv w2, w2, wzr, ne
3:  mov x0, sp
    mov w1, WAIT_N+1
    bl poll
    tbz w0, 31, .Lpoll_ready
    bl __errno_location
    ldr w8, [x0]
    cmp w8, 4
    b.ne .Lpoll_lost
    bl aui_now_ms
    mov x21, x0
    tbnz x20, 63, .Lpoll_prepare
    cmp x21, x22
    b.lo .Lpoll_prepare
    mov w0, 0
    b .Lpoll_end
.Lpoll_ready:
    mov w20, 0
    ldrh w8, [sp, 6]
    tbz w8, 0, 4f
    ldr x0, [x19]
    bl wl_display_dispatch
    tbnz w0, 31, .Lpoll_lost
    mov w20, 1
    b 5f
4:  tst w8, 0x38
    b.ne .Lpoll_lost
5:  ldrh w8, [sp, 6]
    tbz w8, 2, 6f
    ldr x0, [x19]
    bl wl_display_flush
    tbz w0, 31, 6f
    bl __errno_location
    ldr w8, [x0]
    cmp w8, 11
    b.ne .Lpoll_lost
6:  bl aui_now_ms
    mov x21, x0
    mov x23, WAIT_BASE
    add x23, x19, x23
    mov x24, 0
.Lpoll_fire:
    add x9, sp, x24, lsl 3
    ldp x8, x1, [x23]
    cbz x8, .Lpoll_next
    ldr x10, [x9, 80]
    cmp x8, x10
    b.ne .Lpoll_next
    ldr x10, [x9, 144]
    cmp x1, x10
    b.ne .Lpoll_next
    ldr w10, [x9, 8]
    ldr w11, [x23, 24]
    cmp w10, w11
    b.ne .Lpoll_next
    ldrh w2, [x9, 14]
    ldr x10, [x23, 16]
    cbz x10, 7f
    cmp x21, x10
    b.lo 7f
    mov w2, 0
    b 8f
7:  cbz w2, .Lpoll_next
8:  mov x3, x23
    mov x0, x19
    blr x8
    mov w20, 1
.Lpoll_next:
    add x23, x23, 32
    add x24, x24, 1
    cmp x24, WAIT_N
    b.lo .Lpoll_fire
    mov w0, w20
    b .Lpoll_end
.Lpoll_lost:
    mov w0, -1
.Lpoll_end:
    ldp x19, x20, [sp, 208]
    ldp x21, x22, [sp, 224]
    ldp x23, x24, [sp, 240]
    ldr x30, [sp, 256]
    add sp, sp, 272
    ret
