/* ARM64 Android native host. Main-thread-only NativeActivity and ALooper
 * callbacks, no polling thread, global activity, Java shim or input timer. */
#include "../abi.inc"
#include "android.inc"
.weak aui_android_event

.section .data.rel.ro,"aw"
.balign 8
.Lcallbacks:
    .quad .Lstart, .Lresume, .Lsave, .Lpause, .Lstop, .Ldestroy
    .quad .Lfocus, .Lcreated, .Lresized, .Lredraw, .Llost
    .quad .Lqueue_created, .Lqueue_lost, .Lcontent, .Lconfig, .Lmemory
.Lcallbacks_end:
.text
.p2align 2
/* A weak reference lets a bare library omit the example entirely. */
.Lempty:
    mov x2, xzr
    mov x3, xzr
.Levent:
    ldr x9, [x0, ACT_INSTANCE]
    cbz x9, .Lzero
    adrp x9, :got:aui_android_event
    ldr x9, [x9, :got_lo12:aui_android_event]
    cbz x9, .Lzero
    br x9
.Lzero:
    mov x0, xzr
    ret

function aui_android_data
    cbz x0, 1f
    ldr x0, [x0, ACT_INSTANCE]
    cbz x0, 1f
    ldr x0, [x0, APP_DATA]
1:  ret
endfunc aui_android_data
function aui_android_set_data
    cbz x0, 1f
    ldr x0, [x0, ACT_INSTANCE]
    cbz x0, 1f
    str x1, [x0, APP_DATA]
1:  ret
endfunc aui_android_set_data

function ANativeActivity_onCreate
    cbz x0, 3f
    ldr x9, [x0, ACT_CALLBACKS]
    cbz x9, 3f
    stp x19, x20, [sp, -32]!
    stp x21, x30, [sp, 16]
    mov x19, x0
    mov x20, x1
    mov x21, x2
    mov w0, 1
    mov w1, APP_BYTES
    bl calloc
    str x0, [x19, ACT_INSTANCE]
    cbz x0, 1f
    ldr x0, [x19, ACT_CALLBACKS]
    adrp x1, .Lcallbacks
    add x1, x1, :lo12:.Lcallbacks
    mov w2, (.Lcallbacks_end - .Lcallbacks)
    bl memcpy
    mov x0, x19
    mov w1, EV_CREATE
    mov x2, x20
    mov x3, x21
    bl .Levent
    b 2f
1:  mov x0, x19
    bl ANativeActivity_finish
2:  ldp x21, x30, [sp, 16]
    ldp x19, x20, [sp], 32
3:  ret
endfunc ANativeActivity_onCreate
.text
.Lstart:
    mov w1, EV_START
    b .Lempty
.Lsave:
    cbz x1, .Lzero
    str xzr, [x1]
    mov x2, x1
    mov w1, EV_SAVE
    mov w3, 8
    b .Levent
.Lresume:
    act_enter
    cbz x20, 1f
    mov w9, 1
    str w9, [x20, APP_RESUMED]
    notify EV_RESUME
    mov x0, x19
    bl aui_android_draw
1:  act_leave
.Lpause:
    mov w1, EV_PAUSE
    b .Lsuspend
.Lstop:
    mov w1, EV_STOP
.Lsuspend:
    act_enter
    cbz x20, 1f
    mov w21, w1
    str wzr, [x20, APP_RESUMED]
    bl .Lcancel
    mov x0, x19
    mov w1, w21
    bl .Lempty
1:  act_leave
.Lfocus:
    cbz w1, 1f
    mov w1, EV_FOCUS
    b .Lempty
1:  act_enter
    cbz x20, 2f
    bl .Lcancel
    notify EV_BLUR
2:  act_leave
.Lmemory:
    mov w1, EV_LOW_MEMORY
    b .Lempty
.Lcontent:
    cbz x1, 1f
    act_enter
    mov x2, x1
    mov w1, EV_CONTENT
    mov w3, 16
    bl .Levent
    mov x0, x19
    bl aui_android_draw
    act_leave
1:  ret
.Lconfig:
    act_enter
    cbz x20, 1f
    bl .Lcancel
    notify EV_CONFIG
    mov x0, x19
    bl aui_android_draw
1:  act_leave

/* The matching destroy callback releases exactly one acquired reference.
 * Replacements may precede stale callbacks for the previous native window. */
.Lcreated:
    act_enter
    cbz x20, 2f
    cbz x1, 2f
    mov x21, x1
    ldr x9, [x20, APP_WINDOW]
    cmp x9, x21
    b.eq 1f
    cbz x9, 3f
    mov x1, x9
    bl .Llost
3:  mov x0, x21
    bl ANativeWindow_acquire
    str x21, [x20, APP_WINDOW]
    mov x0, x21
    mov w1, 0
    mov w2, 0
    mov w3, 1
    bl ANativeWindow_setBuffersGeometry
    notify EV_WINDOW
1:  mov x0, x19
    bl aui_android_draw
2:  act_leave
.Llost:
    act_enter
    cbz x20, 1f
    cbz x1, 1f
    ldr x21, [x20, APP_WINDOW]
    cmp x21, x1
    b.ne 1f
    str xzr, [x20, APP_WINDOW]
    bl .Lcancel
    mov x0, x21
    bl ANativeWindow_release
    notify EV_WINDOW_LOST
1:  act_leave
.Lresized:
    act_enter
    cbz x20, 1f
    ldr x9, [x20, APP_WINDOW]
    cmp x9, x1
    b.ne 1f
    bl .Lcancel
    mov x0, x19
    bl aui_android_draw
1:  act_leave
.Lredraw:
    ldr x9, [x0, ACT_INSTANCE]
    cbz x9, 1f
    ldr x9, [x9, APP_WINDOW]
    cmp x9, x1
    b.ne 1f
    b aui_android_draw
1:  ret
.Ldestroy:
    act_enter
    cbz x20, 1f
    str wzr, [x20, APP_RESUMED]
    ldr x1, [x20, APP_QUEUE]
    bl .Lqueue_lost
    mov x0, x19
    ldr x1, [x20, APP_WINDOW]
    bl .Llost
    notify EV_DESTROY
    str xzr, [x19, ACT_INSTANCE]
    mov x0, x20
    bl free
1:  act_leave

#include "android_draw.inc"
#include "android_input.inc"
