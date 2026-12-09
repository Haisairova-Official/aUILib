#include "../abi.inc"
#include "../../../platform/wlstate.inc"
.equ TIMER,WAIT_BASE
.equ KEY,TIMER+8
.equ DUE,TIMER+16
.text
internal aui_repeat_info
    cmp w2, 0
    b.le .Ldisable
    tbnz w3, 31, .Ldisable
    mov w4, 1000
    cmp w2, w4
    csel w2, w2, w4, lo
    str w2, [x0, R_RATE]
    str w3, [x0, R_DELAY]
    ldr x4, [x0, TIMER]
    cbz x4, .Lret
    str wzr, [x0, R_REMAINDER]
    ldr w4, [x0, R_TICKED]
    cbz w4, .Lfirst
    stp x0, x30, [sp, -16]!
    bl aui_now_ms
    mov x1, x0
    ldp x0, x30, [sp], 16
    str x1, [x0, DUE]
    b .Ladvance
.Ldisable:
    str wzr, [x0, R_RATE]
.Lstop:
    str xzr, [x0, TIMER]
.Lret:
    ret

internal aui_repeat_key
    cmp w2, 1
    b.eq .Lpress
    ldr w3, [x0, KEY]
    cmp w1, w3
    b.eq .Lstop
    ret
.Lpress:
    ldr w3, [x0, R_RATE]
    cbz w3, .Lret
#ifdef AUI_PLATFORM_WLIME
    ldr w3, [x0, R_COMPOSING]
    cbnz w3, .Lret
#endif
    ldr x3, [x0, XKB]
    cbz x3, .Lret
    stp x19, x20, [sp, -32]!
    str x30, [sp, 16]
    mov x19, x0
    mov w20, w1
    mov x0, x3
    bl xkb_state_get_keymap
    mov w1, w20
    bl xkb_keymap_key_repeats
    cbz w0, 1f
    bl aui_now_ms
    str x0, [x19, R_START]
    str wzr, [x19, R_TICKED]
    str wzr, [x19, R_REMAINDER]
    str x20, [x19, KEY]
    mov x1, -1
    str x1, [x19, TIMER+24]
    adr x1, .Ltick
    str x1, [x19, TIMER]
    mov x0, x19
    bl .Lfirst
1:  ldr x30, [sp, 16]
    ldp x19, x20, [sp], 32
    ret
.Lfirst:
    ldr w1, [x0, R_DELAY]
    ldr x2, [x0, R_START]
    adds x1, x1, x2
    cinc x1, x1, eq
    str x1, [x0, DUE]
    ret

/* A late wakeup can yield a single repeat. Never borrow a real serial. */
.Ltick:
    stp x19, x20, [sp, -32]!
    stp x21, x30, [sp, 16]
    mov x19, x0
    mov w20, w1
    ldr x2, [x0, XKB]
    cbz x2, .Lcancel
    mov w1, 6
    bl aui_queue_event
    ldr w1, [x0]
    cmp w1, 6
    b.ne .Lcancel
    mov x21, x0
    mov w1, 2
    str w1, [x21, 12]
    str wzr, [x21, 28]
    ldr x0, [x19, XKB]
    mov w1, w20
    bl xkb_state_key_get_one_sym
    str w0, [x21, 16]
    ldr x0, [x19, XKB]
    mov w1, w20
    bl xkb_state_key_get_utf32
    str w0, [x21, 24]
    mov w1, 1
    str w1, [x19, R_TICKED]
    mov x0, x19
    bl .Ladvance
    bl aui_now_ms
    ldr x1, [x19, DUE]
    cmp x1, x0
    b.hi .Ldone
    str x0, [x19, DUE]
    str wzr, [x19, R_REMAINDER]
    mov x0, x19
    bl .Ladvance
    b .Ldone
.Lcancel:
    str xzr, [x19, TIMER]
.Ldone:
    ldp x21, x30, [sp, 16]
    ldp x19, x20, [sp], 32
    ret
.Ladvance:
    ldr w1, [x0, R_REMAINDER]
    ldr w2, [x0, R_RATE]
    add w1, w1, 1000
    udiv w3, w1, w2
    msub w1, w3, w2, w1
    str w1, [x0, R_REMAINDER]
    ldr x2, [x0, DUE]
    add x2, x2, x3
    str x2, [x0, DUE]
    ret
