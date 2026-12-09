#include "../abi.inc"
#include "../../../platform/wlstate.inc"
#include "../../../platform/wlgroup_popup.inc"
function aui_window_popup
    cbz x0, .Lbad
    cbz x1, .Lbad
    ldp w4, w5, [x0, WIDTH]
    ldp w6, w7, [x1]
    subs w4, w4, w6
    b.lo .Lbad
    subs w5, w5, w7
    b.lo .Lbad
    ldp w6, w7, [x1, 8]
    cmp w6, 0
    b.le .Lbad
    cmp w7, 0
    b.le .Lbad
    cmp w6, w4
    b.hi .Lbad
    cmp w7, w5
    b.hi .Lbad
    mov x4, x0
    mov x5, x1
    mov x0, xzr
    mov x1, xzr
    b aui_group_create
.Lbad:
    mov x0, xzr
    ret
endfunc aui_window_popup
.text
.macro popup_req op,iface=0,drop=0
    mov w1, \op
.if \iface == 0
    mov x2, xzr
.endif
    mov w3, 1
    mov w4, \drop
    mov x5, sp
    bl wl_proxy_marshal_array_flags
.endm
internal aui_popup_setup
    sub sp, sp, 64
    stp x19, x20, [sp, 32]
    stp x21, x30, [sp, 48]
    mov x19, x0
    mov x20, x1
    str xzr, [sp]
    ldr x0, [x19, WM]
    adrp x2, aui_group_positioner
    add x2, x2, :lo12:aui_group_positioner
    popup_req 1, 1
    cbz x0, .Lfinish
    mov x21, x0
    ldp w6, w7, [x19, WIDTH]
    stp x6, x7, [sp]
    popup_req 1
    ldp w6, w7, [x20]
    ldp w8, w9, [x20, 8]
    stp x6, x7, [sp]
    stp x8, x9, [sp, 16]
    mov x0, x21
    popup_req 2
    /* Anchor bottom-left, gravity bottom-right, allow slide and flip. */
    mov w6, 6
    str w6, [sp]
    mov x0, x21
    popup_req 3
    mov w6, 8
    str w6, [sp]
    mov x0, x21
    popup_req 4
    mov w6, 15
    str w6, [sp]
    mov x0, x21
    popup_req 5
    ldr x6, [x19, WG_PARENT]
    ldr x6, [x6, XDG]
    stp xzr, x6, [sp]
    str x21, [sp, 16]
    ldr x0, [x19, XDG]
    adrp x2, aui_group_popup
    add x2, x2, :lo12:aui_group_popup
    popup_req 2, 1
    str x0, [x19, TOP]
    mov x0, x21
    popup_req 0, 0, 1
    ldr x0, [x19, TOP]
    cbz x0, .Lfinish
    adrp x1, .Lpopup_listener
    add x1, x1, :lo12:.Lpopup_listener
    mov x2, x19
    bl wl_proxy_add_listener
    cmp w0, 0
    cset w0, eq
.Lfinish:
    ldp x19, x20, [sp, 32]
    ldp x21, x30, [sp, 48]
    add sp, sp, 64
    ret
.Lpopup_configure:
    cmp w4, 0
    b.le 1f
    cmp w5, 0
    b.le 1f
    stp w4, w5, [x0, WIDTH]
1:  ret
.Lpopup_done:
    mov w1, 1
    str w1, [x0, CLOSED]
    ret
