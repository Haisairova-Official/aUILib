#include "../abi.inc"
#include "../../../platform/wlstate.inc"
.hidden aui_group_create
function aui_window_child
    cbz x0, 1f
    mov x5, x0
    mov x0, x1
    mov x1, x2
    mov w2, w3
    mov w3, w4
    mov x4, x5
    mov x5, xzr
    b aui_group_create
1:  ret
endfunc aui_window_child
function aui_window_parent
    cbz x0, 1f
    ldr x0, [x0, WG_PARENT]
    cbz x0, 1f
    mov x2, WG_RETIRED
    ldrb w1, [x0, x2]
    cmp w1, 0
    csel x0, x0, xzr, eq
1:  ret
endfunc aui_window_parent
.text
internal aui_group_connect
    cbnz x1, 1f
    mov x0, xzr
    b wl_display_connect
1:  mov x3, WG_MAPPED
    ldrb w4, [x1, x3]
    cbz w4, .Lbad
    ldr w4, [x1, CLOSED]
    cbnz w4, .Lbad
#ifdef AUI_PLATFORM_WLPOPUP
    mov x3, WG_POPUP
    cbz x2, 3f
    ldr x4, [x1, WG_CHILD]
2:  cbz x4, 4f
    ldrb w5, [x4, x3]
    cbnz w5, .Lbad
    ldr x4, [x4, WG_NEXT]
    b 2b
3:  ldrb w5, [x1, x3]
    cbnz w5, .Lbad
    b 5f
4:  mov w5, 1
    strb w5, [x0, x3]
#endif
5:  ldr x4, [x1, WG_CHILD]
    str x4, [x0, WG_NEXT]
    str x1, [x0, WG_PARENT]
    str x0, [x1, WG_CHILD]
    ldr x0, [x1, DISPLAY]
    ret
.Lbad:
    mov x0, xzr
    ret

/* Deferred teardown keeps the display and its seat objects alive. */
internal aui_group_retire
    ldr x2, [x0, WG_CHILD]
    cbz x2, 5f
    mov x3, WG_RETIRED
    mov w4, 1
    strb w4, [x0, x3]
    str w4, [x0, CLOSED]
1:  str w4, [x2, CLOSED]
    ldr x3, [x2, WG_CHILD]
    cbnz x3, 3f
2:  ldr x3, [x2, WG_NEXT]
    cbnz x3, 3f
    ldr x2, [x2, WG_PARENT]
    cmp x2, x0
    b.ne 2b
    mov w0, 0
    ret
3:  mov x2, x3
    b 1b
5:  mov w0, 1
    ret
internal aui_group_drop
    ldr x3, [x2, WG_PARENT]
    cbz x3, .Llocal
    cmp w1, WM
    b.eq .Ldestroy
    cmp w1, VP
    b.lo .Llocal
    cmp w1, PTRDEV
    b.lo .Ldestroy
    cmp w1, CUR
    b.eq .Ldestroy
#ifdef AUI_PLATFORM_WLREPEAT
    ldr w3, [x2, SEAT_VERSION]
    cmp w3, 3
    b.lo .Llocal
    cmp w1, PTRDEV
    cset w1, eq
    b 1f
#endif
.Llocal:
    b wl_proxy_destroy
.Ldestroy:
    mov w1, 0
1:  mov x2, xzr
    mov w3, 1
    mov w4, 1
    mov x5, xzr
    b wl_proxy_marshal_array_flags
internal aui_group_release
    ldr x1, [x0, WG_PARENT]
    cbnz x1, 1f
    ldr x0, [x0, DISPLAY]
    cbz x0, 4f
    b wl_display_disconnect
1:  mov x2, WG_CHILD
    add x2, x1, x2
    mov x4, WG_NEXT
2:  ldr x3, [x2]
    cmp x3, x0
    b.eq 3f
    add x2, x3, x4
    b 2b
3:  ldr x3, [x0, WG_NEXT]
    str x3, [x2]
    ldr x3, [x1, WG_CHILD]
    cbnz x3, .Lflush
    mov x3, WG_RETIRED
    ldrb w3, [x1, x3]
    cbz w3, .Lflush
    mov x0, x1
    b aui_window_destroy
.Lflush:
    ldr x0, [x0, DISPLAY]
    b wl_display_flush
4:  ret
