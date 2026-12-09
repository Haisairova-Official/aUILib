/* xdg-decoration v1. Use the negotiated mode only after surface.configure. */
#include "../abi.inc"
#include "../../../platform/wlstate.inc"
#include "../../../platform/wldecoration.inc"

.macro save_dec
    sub sp, sp, 64
    stp x19, x20, [sp, 32]
    str x30, [sp, 48]
    mov x19, x0
.endm
.macro restore_dec
    ldp x19, x20, [sp, 32]
    ldr x30, [sp, 48]
    add sp, sp, 64
    ret
.endm
.macro req op,new=0,drop=0
    mov w1, \op
.if !\new
    mov x2, 0
.endif
    mov w3, 1
    mov w4, \drop
    mov x5, sp
    bl wl_proxy_marshal_array_flags
.endm
.macro addr dst,sym
    adrp \dst, \sym
    add \dst, \dst, :lo12:\sym
.endm

internal aui_dec_global
    ldr x3, [x0, TOP]
    cbnz x3, .Lret
    ldr x3, [x0, D_MANAGER]
    cbnz x3, .Lret
    ldrb w3, [x2]
    cmp w3, 'z'
    b.ne .Lret
    save_dec
    mov w20, w1
    mov x0, x2
    addr x1, .Lmanager_name
    bl strcmp
    cbnz w0, 1f
    ldr x0, [x19, REG]
    addr x2, .Lmanager
    ldr x3, [x2]
    stp x20, x3, [sp]
    mov x4, 1
    stp x4, xzr, [sp, 16]
    req 0,1
    str x0, [x19, D_MANAGER]
    str w20, [x19, D_ID]
1:  restore_dec
.Lret:
    ret

internal aui_dec_attach
    save_dec
    ldr x0, [x19, D_MANAGER]
    cbz x0, 1f
    ldr x1, [x19, TOP]
    stp xzr, x1, [sp]
    addr x2, .Ldecoration
    req 1,1
    cbz x0, 2f
    str x0, [x19, D_PROTO]
    addr x1, .Llistener
    mov x2, x19
    bl wl_proxy_add_listener
    tbnz w0, 31, 2f
    ldr x0, [x19, D_PROTO]
    mov x1, 2
    str x1, [sp]
    req 1
1:  mov w0, 1
    b 3f
2:  mov w0, 0
3:  restore_dec

/* A global removal has no effect on an existing decoration. */
internal aui_dec_remove
    ldr w2, [x0, D_ID]
    cmp w1, w2
    b.ne .Lret
    save_dec
    b .Lmanager_drop
internal aui_dec_dispose
    save_dec
    ldr x0, [x19, D_PROTO]
    cbz x0, .Lmanager_drop
    str xzr, [x19, D_PROTO]
    req 0,0,1
.Lmanager_drop:
    str wzr, [x19, D_ID]
    ldr x0, [x19, D_MANAGER]
    cbz x0, 1f
    str xzr, [x19, D_MANAGER]
    req 0,0,1
1:  restore_dec

.Lconfigure_mode:
    sub w3, w2, 1
    cmp w3, 1
    b.hi .Lret
    ldr w3, [x0, D_PENDING]
    bfi w3, w2, 0, 2
    str w3, [x0, D_PENDING]
    ret
internal aui_dec_toplevel
    cmp w2, 0
    b.le 1f
    str w2, [x0, WIDTH]
1:  cmp w3, 0
    b.le 2f
    str w3, [x0, HEIGHT]
2:  ldr w1, [x0, D_PENDING]
    and w1, w1, 3
    cbz x4, .Lstore
    ldr x2, [x4]
    ldr x3, [x4, 16]
    lsr x2, x2, 2
    cbz x2, .Lstore
.Lstate:
    ldr w4, [x3], 4
    cmp w4, 1
    b.ne 1f
    orr w1, w1, 4
1:  cmp w4, 2
    b.ne 2f
    orr w1, w1, 8
2:  cmp w4, 4
    b.ne 3f
    orr w1, w1, 16
3:  subs x2, x2, 1
    b.ne .Lstate
.Lstore:
    str w1, [x0, D_PENDING]
    ret

function aui_window_decoration
    cbz x0, .Linvalid
#ifdef AUI_PLATFORM_WLPOPUP
    mov x2, WG_POPUP
    ldrb w2, [x0, x2]
    cbnz w2, .Linvalid
#endif
    ldr x2, [x0, TOP]
    cbz x2, .Linvalid
    cmn w1, 1
    b.eq .Lquery
    cmp w1, 2
    b.hi .Linvalid
    ldr w2, [x0, D_POLICY]
    str w1, [x0, D_POLICY]
    ldr x3, [x0, D_PROTO]
    cbz x3, .Lquery
    eor w2, w1, w2
    tbz w2, 0, .Lquery
    save_dec
    mov x0, x3
    and w1, w1, 1
    mov w2, 2
    sub w1, w2, w1
    str x1, [sp]
    req 1
    mov x0, x19
    bl .Lquery
    restore_dec
.Lquery:
    ldr w1, [x0, D_POLICY]
    ldr x2, [x0, D_PROTO]
    ldr w0, [x0, D_APPLIED]
    cbz x2, .Lpolicy
    orr w0, w0, 32
    tst w0, 3
    b.ne .Lpolicy
    orr w0, w0, 64
    ret
.Lpolicy:
    and w0, w0, -2
    tbnz w0, 1, 1f
    tbnz w0, 3, 1f
    cmp w1, 2
    b.eq 1f
    orr w0, w0, 1
1:  ret
.Linvalid:
    mov w0, -1
    ret
endfunc aui_window_decoration
