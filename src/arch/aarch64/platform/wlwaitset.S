/* Poll host descriptors, live Wayland connections and protocol deadlines
 * together. Keep payloads and events in their owning window until poll. */
#include "../abi.inc"
#include "../../../platform/wlstate.inc"

function aui_wait_now
#ifdef AUI_HAS_WAIT
    b aui_now_ms
#else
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
#endif
endfunc aui_wait_now

function aui_wait
    cbz x0, .Linvalid
    sub w8, w1, 1
    cmp w8, 15
    b.hi .Linvalid
    stp x19, x20, [sp, -64]!
    stp x21, x22, [sp, 16]
    stp x23, x24, [sp, 32]
    str x30, [sp, 48]
    sub sp, sp, 1152
    mov x19, x0
    mov w1, w1
    add x20, x0, x1, lsl 5
    mov x21, -1
    tbnz w2, 31, .Lretry
    mov w21, w2
    bl aui_wait_now
    add x21, x21, x0
.Lretry:
    mov x22, x21
    mov x23, x19
.Lpending:
    str wzr, [x23, 24]
    ldr x0, [x23]
    cbz x0, 1f
    ldr x0, [x0, DISPLAY]
    bl wl_display_dispatch_pending
    tbnz w0, 31, .Lerr
1:  add x23, x23, 32
    cmp x23, x20
    b.lo .Lpending
    mov x0, sp
    mov w1, -1
    mov w2, 1152
    bl memset
    mov x23, x19
    mov x24, sp
.Lsource:
    ldp x0, x8, [x23]
    cbz x8, 1f
    cmp x8, x22
    csel x22, x8, x22, lo
1:  cbnz x0, .Lwindow
    ldp w8, w9, [x23, 16]
    cmn w8, 1
    b.lt .Lerr
    mov w10, 5
    bic w10, w9, w10
    cbnz w10, .Lerr
    stp w8, w9, [x24]
    b .Lnext
.Lwindow:
    ldr x0, [x0, DISPLAY]
    bl wl_display_get_fd
    tbnz w0, 31, .Lerr
    mov w8, 1
    stp w0, w8, [x24]
    ldr x0, [x23]
    ldr x0, [x0, DISPLAY]
    bl wl_display_flush
    tbz w0, 31, 1f
    bl __errno_location
    ldr w8, [x0]
    cmp w8, 11
    b.ne .Lerr
    mov w8, 5
    strh w8, [x24, 4]
1:  ldr x0, [x23]
    ldp w8, w9, [x0, HEAD]
    cmp w8, w9
    b.ne 2f
    ldr w8, [x0, CLOSED]
    cbz w8, 3f
2:  mov w8, 131072
    str w8, [x23, 24]
    mov x22, 0
3:
#ifdef AUI_HAS_WAIT
    mov x8, WAIT_BASE
    add x0, x0, x8
    mov x9, 1
.Lslot:
    ldr x8, [x0]
    cbz x8, 4f
    ldp x8, x10, [x0, 16]
    str x10, [x24, x9, lsl 3]
    cbz x8, 4f
    cmp x8, x22
    csel x22, x8, x22, lo
4:  add x0, x0, 32
    add x9, x9, 1
    cmp x9, WAIT_N
    b.ls .Lslot
#endif
.Lnext:
    add x23, x23, 32
    add x24, x24, 72
    cmp x23, x20
    b.lo .Lsource
    bl aui_wait_now
    mov w2, -1
    cmn x22, 1
    b.eq 1f
    subs x8, x22, x0
    csel x8, x8, xzr, hi
    mov x2, 0x7fffffff
    cmp x8, x2
    csel x2, x8, x2, lo
1:  mov x0, sp
    sub x1, x24, x0
    lsr x1, x1, 3
    bl poll
    tbz w0, 31, .Lready
    bl __errno_location
    ldr w8, [x0]
    cmp w8, 4
    b.eq .Lretry
    b .Lerr
.Lready:
    bl aui_wait_now
    mov x22, x0
    mov x23, x19
    mov x24, sp
    mov w0, 0
.Lcollect:
    ldr w2, [x23, 24]
    ldr x1, [x23]
    ldrh w8, [x24, 6]
    cbnz x1, .Lcheck
    mov w2, w8
    b .Ltimer
.Lcheck:
    cbnz w8, .Lmark
#ifdef AUI_HAS_WAIT
    mov x8, WAIT_BASE
    add x1, x1, x8
    add x9, x24, 14
    mov w10, WAIT_N
.Lcheckslot:
    ldrh w8, [x9], 8
    cbnz w8, .Lmark
    ldr x8, [x1]
    cbz x8, 1f
    ldr x8, [x1, 16]
    cbz x8, 1f
    cmp x8, x22
    b.ls .Lmark
1:  add x1, x1, 32
    subs w10, w10, 1
    b.ne .Lcheckslot
#endif
    b .Ltimer
.Lmark:
    orr w2, w2, 131072
.Ltimer:
    ldr x8, [x23, 8]
    cbz x8, 1f
    cmp x8, x22
    b.hi 1f
    orr w2, w2, 65536
1:  str w2, [x23, 24]
    cmp w2, 0
    cinc w0, w0, ne
    add x23, x23, 32
    add x24, x24, 72
    cmp x23, x20
    b.lo .Lcollect
    cbnz w0, .Lend
    cmp x22, x21
    b.lo .Lretry
    b .Lend
.Lerr:
    mov w0, -1
.Lend:
    add sp, sp, 1152
    ldp x21, x22, [sp, 16]
    ldp x23, x24, [sp, 32]
    ldr x30, [sp, 48]
    ldp x19, x20, [sp], 64
    ret
.Linvalid:
    mov w0, -1
    ret
endfunc aui_wait
