/* ANativeWindow_Buffer occupies [sp,sp+48), AuiSurface starts at sp+48.
 * RGBA/RGBX can be painted in place. Packed 565 needs a 32-bit scratch
 * surface only for the duration of the current frame. */
function aui_android_draw
    cbz x0, .Ldraw_idle
    act_enter
    cbz x20, .Ldraw_skip
    ldr x21, [x20, APP_WINDOW]
    cbz x21, .Ldraw_skip
    ldr w9, [x20, APP_RESUMED]
    cbz w9, .Ldraw_skip
    ldr w9, [x20, APP_DRAWING]
    cbnz w9, .Ldraw_skip
    adrp x9, :got:aui_android_event
    ldr x9, [x9, :got_lo12:aui_android_event]
    cbz x9, .Ldraw_skip
    mov w9, 1
    str w9, [x20, APP_DRAWING]
    sub sp, sp, 112
    stp x22, x23, [sp, 80]
    stp x24, x25, [sp, 96]
    mov x0, x21
    mov x1, sp
    mov x2, xzr
    bl ANativeWindow_lock
    cbnz w0, .Ldraw_error
    ldp w23, w24, [sp]
    ldp w25, w10, [sp, 8]
    ldr x22, [sp, 16]
    cbz x22, .Ldraw_reject
    sub w9, w23, 1
    sub w11, w24, 1
    orr w9, w9, w11
    cmp w9, 16384
    b.hs .Ldraw_reject
    cmp w25, w23
    b.lt .Ldraw_reject
    stp w23, w24, [sp, 56]
    cmp w10, 4
    b.eq .Ldraw_565
    sub w10, w10, 1
    cmp w10, 1
    b.hi .Ldraw_reject
    str x22, [sp, 48]
    str w25, [sp, 64]
    b .Lpaint
.Ldraw_565:
    umull x0, w23, w24
    lsl x0, x0, 2
    bl malloc
    cbz x0, .Ldraw_reject
    str x0, [sp, 48]
    str w23, [sp, 64]
.Lpaint:
    mov x0, x19
    mov w1, EV_DRAW
    add x2, sp, 48
    mov w3, 24
    bl .Levent
    ldr w9, [sp, 12]
    cmp w9, 4
    b.eq .Lpack_565

    /* B,G,R,A in little-endian memory -> R,G,B,A. Never touch row padding. */
    mov x9, x22
    sub w10, w25, w23
.Lrgba_row:
    mov w11, w23
    cmp w11, 16
    b.lo .Lrgba_tail
1:  ld4 {v0.16b,v1.16b,v2.16b,v3.16b}, [x9]
    mov v4.16b, v0.16b
    mov v0.16b, v2.16b
    mov v2.16b, v4.16b
    st4 {v0.16b,v1.16b,v2.16b,v3.16b}, [x9], 64
    sub w11, w11, 16
    cmp w11, 16
    b.hs 1b
    cbz w11, .Lrgba_next
.Lrgba_tail:
    ldrb w12, [x9]
    ldrb w13, [x9, 2]
    strb w12, [x9, 2]
    strb w13, [x9], 4
    subs w11, w11, 1
    b.ne .Lrgba_tail
.Lrgba_next:
    add x9, x9, x10, lsl 2
    subs w24, w24, 1
    b.ne .Lrgba_row
    b .Ldraw_post
.Lpack_565:
    ldr x0, [sp, 48]
    mov x9, x0
    sub w10, w25, w23
1:  mov w11, w23
2:  ldr w12, [x9], 4
    ubfx w13, w12, 3, 5
    ubfx w14, w12, 10, 6
    bfi w13, w14, 5, 6
    ubfx w14, w12, 19, 5
    bfi w13, w14, 11, 5
    strh w13, [x22], 2
    subs w11, w11, 1
    b.ne 2b
    add x22, x22, x10, lsl 1
    subs w24, w24, 1
    b.ne 1b
    bl free
.Ldraw_post:
    mov x0, x21
    bl ANativeWindow_unlockAndPost
    cbnz w0, .Ldraw_error
    mov w0, 1
    b .Ldraw_return
.Ldraw_reject:
    /* A successful lock must always be paired with exactly one unlock. */
    mov x0, x21
    bl ANativeWindow_unlockAndPost
.Ldraw_error:
    mov w0, -1
.Ldraw_return:
    str wzr, [x20, APP_DRAWING]
    ldp x22, x23, [sp, 80]
    ldp x24, x25, [sp, 96]
    add sp, sp, 112
    b .Ldraw_end
.Ldraw_skip:
    mov w0, 0
.Ldraw_end:
    act_leave
.Ldraw_idle:
    mov w0, 0
    ret
endfunc aui_android_draw
