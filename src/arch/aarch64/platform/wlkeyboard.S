#include "../abi.inc"
#include "../../../platform/wlstate.inc"
.section .data.rel.ro,"aw"
.balign 8
.hidden aui_key_listener
.globl aui_key_listener
aui_key_listener: .quad .Lmap,.Lnoop,.Lblur,.Lkey,.Lmods
#ifdef AUI_PLATFORM_WLREPEAT
    .quad aui_repeat_info
#endif
.text
.Lnoop:
#ifdef AUI_PLATFORM_WLGROUP
    ldr x5, [x0, SURF]
    cmp x5, x3
    cset w5, eq
    mov x6, WG_KEY
    strb w5, [x0, x6]
#ifdef AUI_PLATFORM_WLCLIPBOARD
    b.ne .Lignore
    b aui_clip_focus
#endif
#endif
.Lignore:
    ret
.Lblur:
#ifdef AUI_PLATFORM_WLGROUP
    ldr x5, [x0, SURF]
    cmp x5, x3
    b.ne .Lignore
    mov x6, WG_KEY
    strb wzr, [x0, x6]
#endif
#ifdef AUI_PLATFORM_WLREPEAT
    str xzr, [x0, WAIT_BASE]
#endif
#ifdef AUI_PLATFORM_WLCLIPBOARD
    stp x0, x30, [sp, -16]!
    bl aui_clip_blur
    ldp x0, x30, [sp], 16
#endif
    str wzr, [x0, MODS]
    mov w1, 7
    b aui_queue_event

/* keymap(data, keyboard, format, fd, size). A new keymap invalidates
 * old modifier masks and the held key even when parsing fails. */
.Lmap:
    stp x19, x20, [sp, -64]!
    stp x21, x22, [sp, 16]
    stp x23, x24, [sp, 32]
    str x30, [sp, 48]
    mov x19, x0
    mov w20, w3
    mov w21, w4
    mov w22, w2
#ifdef AUI_PLATFORM_WLREPEAT
    str xzr, [x19, WAIT_BASE]
#endif
    str wzr, [x19, MODS]
    ldr x0, [x19, XKB]
    str xzr, [x19, XKB]
    bl xkb_state_unref
    cmp w22, 1
    b.ne .Lclose
    cmp w21, 2
    b.lo .Lclose
    mov x0, 0
    mov x1, x21
    mov w2, 1
    mov w3, 2
    mov w4, w20
    mov x5, 0
    bl mmap
    cmn x0, 1
    b.eq .Lclose
    mov x22, x0
    mov w0, 0
    bl xkb_context_new
    cbz x0, .Lunmap
    mov x23, x0
    mov x1, x22
    sub x2, x21, 1
    mov w3, 1
    mov w4, 0
    bl xkb_keymap_new_from_buffer
    mov x24, x0
    mov x0, x23
    bl xkb_context_unref
    cbz x24, .Lunmap
    mov x0, x24
    bl xkb_state_new
    str x0, [x19, XKB]
    mov x0, x24
    bl xkb_keymap_unref
.Lunmap:
    mov x0, x22
    mov x1, x21
    bl munmap
.Lclose:
    mov w0, w20
    ldp x21, x22, [sp, 16]
    ldp x23, x24, [sp, 32]
    ldr x30, [sp, 48]
    ldp x19, x20, [sp], 64
    b close

.Lmods:
#ifdef AUI_PLATFORM_WLGROUP
    mov x7, WG_KEY
    ldrb w7, [x0, x7]
    cbz w7, .Lignore
#endif
    orr w7, w3, w4
    orr w7, w7, w5
    str w7, [x0, MODS]
    ldr x0, [x0, XKB]
    cbz x0, .Lignore
    mov w1, w3
    mov w2, w4
    mov w3, w5
    mov w4, 0
    mov w5, 0
    b xkb_state_update_mask

.Lkey:
#ifdef AUI_PLATFORM_WLGROUP
    mov x7, WG_KEY
    ldrb w7, [x0, x7]
    cbz w7, .Lignore
#endif
    stp x19, x20, [sp, -48]!
    stp x21, x22, [sp, 16]
    stp x23, x30, [sp, 32]
    mov x19, x0
    mov w20, w2
    add w21, w4, 8
    mov w22, w5
#ifdef AUI_PLATFORM_WLCLIPBOARD
    cmp w22, 1
    b.ne 1f
    str w20, [x19, CLIP_SERIAL]
1:
#endif
    mov w1, 6
    bl aui_queue_event
    ldr w1, [x0]
    cmp w1, 6
    b.ne .Lreturn
    mov x23, x0
    str w20, [x23, 28]
    str w22, [x23, 12]
    ldr x0, [x19, XKB]
    cbz x0, .Lreturn
    mov w1, w21
    bl xkb_state_key_get_one_sym
    str w0, [x23, 16]
    ldr x0, [x19, XKB]
    mov w1, w21
    bl xkb_state_key_get_utf32
    str w0, [x23, 24]
#ifdef AUI_PLATFORM_WLREPEAT
    mov x0, x19
    mov w1, w21
    mov w2, w22
    bl aui_repeat_key
#endif
.Lreturn:
    ldp x21, x22, [sp, 16]
    ldp x23, x30, [sp, 32]
    ldp x19, x20, [sp], 48
    ret
