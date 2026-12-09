.text
.p2align 2
/* Deliver cancellation before recycling the window, queue or focus. */
.Lcancel:
    ldr w9, [x20, APP_TOUCHING]
    cbz w9, .Lzero
    str wzr, [x20, APP_TOUCHING]
    str x30, [sp, -32]!
    mov x9, TOUCH_CANCEL_ALL
    str x9, [sp, 8]
    stp xzr, xzr, [sp, 16]
    mov x0, x19
    mov w1, EV_TOUCH
    add x2, sp, 8
    mov w3, 24
    bl .Levent
    ldr x30, [sp], 32
    ret

.Lqueue_created:
    act_enter
    cbz x20, 1f
    cbz x1, 1f
    mov x21, x1
    ldr x1, [x20, APP_QUEUE]
    cmp x1, x21
    b.eq 1f
    cbz x1, 2f
    bl .Lqueue_lost
2:  bl ALooper_forThread
    cbz x0, 1f
    mov x1, x0
    mov x0, x21
    mov w2, -1
    adrp x3, .Linput_ready
    add x3, x3, :lo12:.Linput_ready
    mov x4, x19
    str x21, [x20, APP_QUEUE]
    bl AInputQueue_attachLooper
1:  act_leave
.Lqueue_lost:
    act_enter
    cbz x20, 1f
    cbz x1, 1f
    ldr x9, [x20, APP_QUEUE]
    cmp x9, x1
    b.ne 1f
    str xzr, [x20, APP_QUEUE]
    mov x0, x1
    bl AInputQueue_detachLooper
    bl .Lcancel
1:  act_leave

/* ALooper callback (fd, events, activity). Pre-dispatched events return
 * through the framework and must not be finished by this invocation. */
.Linput_ready:
    mov x0, x2
    act_enter
    cbz x20, .Lremove_fd
    ldr x21, [x20, APP_QUEUE]
    cbz x21, .Lremove_fd
    sub sp, sp, 32
    stp x22, x23, [sp, 16]
    mov w23, 0
.Lnext_input:
    mov x0, x21
    mov x1, sp
    bl AInputQueue_getEvent
    cbnz w0, .Linput_done
    ldr x22, [sp]
    mov x0, x21
    mov x1, x22
    bl AInputQueue_preDispatchEvent
    cbnz w0, .Lnext_input
    ldr w9, [x20, APP_RESUMED]
    cbz w9, .Lpass_input
    mov x0, x22
    bl AInputEvent_getType
    cmp w0, 2
    b.eq .Lmotion
    cmp w0, 1
    b.ne .Lpass_input
    mov x0, x22
    bl AKeyEvent_getKeyCode
    cmp w0, 4
    b.ne .Lpass_input
    mov x0, x22
    bl AKeyEvent_getAction
    cmp w0, 1
    b.ne .Lhandled
    mov x0, x22
    bl AKeyEvent_getFlags
    tbnz w0, 5, .Lhandled
    notify EV_BACK
    orr w23, w23, w0
    tbnz w0, 0, .Lhandled
    mov x0, x19
    bl ANativeActivity_finish
    b .Lhandled
.Lmotion:
    ldr x9, [x20, APP_WINDOW]
    cbz x9, .Lpass_input
    mov x0, x19
    mov x1, x22
    bl .Ltouch
    orr w23, w23, w0
    tbz w0, 0, .Lpass_input
.Lhandled:
    mov w2, 1
    b .Lfinish_input
.Lpass_input:
    mov w2, 0
.Lfinish_input:
    mov x0, x21
    mov x1, x22
    bl AInputQueue_finishEvent
    b .Lnext_input
.Linput_done:
    tbz w23, 1, 1f
    mov x0, x19
    bl aui_android_draw
1:  ldp x22, x23, [sp, 16]
    add sp, sp, 32
    mov w0, 1
    b .Lfd_return
.Lremove_fd:
    mov w0, 0
.Lfd_return:
    act_leave

/* Motion indices are transient. Only getPointerId crosses the host ABI.
 * A move describes all pointers. A down or up describes one changed index. */
.Ltouch:
    act_enter
    sub sp, sp, 64
    stp x22, x23, [sp, 32]
    stp x24, x25, [sp, 48]
    mov x21, x1
    mov x0, x21
    bl AMotionEvent_getAction
    and w9, w0, 255
    ubfx w22, w0, 8, 8
    mov w25, 1
    cmp w9, 3
    b.eq .Ltouch_cancel
    cmp w9, 2
    b.eq .Ltouch_move
    cmp w9, 5
    b.eq .Ltouch_down
    cmp w9, 6
    b.eq .Ltouch_up
    mov w22, 0
    cbz w9, .Ltouch_start
    cmp w9, 1
    b.ne .Ltouch_skip
    str wzr, [x20, APP_TOUCHING]
.Ltouch_up:
    mov w24, TOUCH_UP
    b .Ltouch_count
.Ltouch_start:
    bl .Lcancel
.Ltouch_down:
    mov w24, TOUCH_DOWN
    b .Ltouch_count
.Ltouch_move:
    mov w22, 0
    mov w24, TOUCH_MOVE
.Ltouch_count:
    mov x0, x21
    bl AMotionEvent_getPointerCount
    cmp x0, 32
    b.hi .Ltouch_skip
    cmp x22, x0
    b.hs .Ltouch_skip
    add w9, w22, 1
    cmp w24, TOUCH_MOVE
    csel w23, w0, w9, eq
    cmp w24, TOUCH_DOWN
    b.ne 1f
    mov w9, 1
    str w9, [x20, APP_TOUCHING]
1:  str w24, [sp]
    mov x0, x21
    bl AMotionEvent_getEventTime
    mov w9, 0x4240
    movk w9, 0xf, lsl 16
    udiv x0, x0, x9
    stp w0, wzr, [sp, 16]
.Ltouch_next:
    mov x0, x21
    mov w1, w22
    bl AMotionEvent_getPointerId
    str w0, [sp, 4]
    mov x0, x21
    mov w1, w22
    bl AMotionEvent_getX
    fcvtzs w9, s0
    str w9, [sp, 8]
    mov x0, x21
    mov w1, w22
    bl AMotionEvent_getY
    fcvtzs w9, s0
    str w9, [sp, 12]
    mov x0, x19
    mov w1, EV_TOUCH
    mov x2, sp
    mov w3, 24
    bl .Levent
    orr w25, w25, w0
    add w22, w22, 1
    cmp w22, w23
    b.lo .Ltouch_next
    b .Ltouch_end
.Ltouch_cancel:
    bl .Lcancel
    orr w25, w25, w0
    b .Ltouch_end
.Ltouch_skip:
    mov w25, 0
.Ltouch_end:
    mov w0, w25
    ldp x22, x23, [sp, 32]
    ldp x24, x25, [sp, 48]
    add sp, sp, 64
    act_leave
