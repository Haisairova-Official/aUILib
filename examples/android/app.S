/* Link as the application, never part of the reusable backend. A row of
 * pixels is the layout unit, so the same geometry drives drawing and taps. */
#include "../../src/arch/aarch64/abi.inc"
#include "../../src/arch/aarch64/platform/android.inc"

.equ DEMO_BUTTON, 0
.equ DEMO_FIELD, 16
.equ DEMO_CONTENT, 32
.equ DEMO_CONTACTS, 48
.equ DEMO_EDITOR, 304
.equ DEMO_COUNT, 312
.equ DEMO_TEXT, 316
#ifdef AUI_PLATFORM_ANDROIDIME
/* This example saves one UTF-8 value of at most 1023 bytes plus NUL.
 * A longer value is omitted from saved state. ime_read never copies a
 * partial UTF-8 sequence. Applications can first query the required size
 * with dst=NULL and capacity=0, then allocate their own snapshots. */
.equ TEXT_BYTES, 1024
.equ SAVE_BYTES, 4 + TEXT_BYTES
#else
.equ SAVE_BYTES, 4
#endif
.equ DEMO_BYTES, DEMO_COUNT + SAVE_BYTES

.hidden aui_android_event
function aui_android_event
    sub sp, sp, 160
    stp x19, x20, [sp, 64]
    stp x21, x22, [sp, 80]
    stp x23, x24, [sp, 96]
    stp x25, x26, [sp, 112]
    stp x27, x28, [sp, 128]
    str x30, [sp, 144]
    mov x19, x0
    mov w22, w1
    mov x21, x2
    mov x23, x3
    cmp w22, EV_CREATE
    b.eq .Lnew_app
    bl aui_android_data
    cbz x0, .Ldone
    mov x20, x0
    cmp w22, EV_DESTROY
    b.eq .Lfree_app
    cmp w22, EV_DRAW
    b.eq .Lframe
    cmp w22, EV_TOUCH
    b.eq .Linput
    cmp w22, EV_CONTENT
    b.eq .Lbounds
    cmp w22, EV_SAVE
    b.eq .Lsave_app
#ifdef AUI_PLATFORM_ANDROIDIME
    cmp w22, EV_PAUSE
    b.eq .Lhide
    cmp w22, EV_WINDOW_LOST
    b.eq .Lhide
    cmp w22, EV_BACK
    b.eq .Lhide
#endif
    b .Lignored
.Lnew_app:
    mov w0, 1
    mov w1, DEMO_BYTES
    bl calloc
    cbz x0, .Ldone
    mov x20, x0
    cbz x21, 1f
    cmp x23, SAVE_BYTES
    b.ne 1f
    add x0, x20, DEMO_COUNT
    mov x1, x21
    mov w2, SAVE_BYTES
    bl memcpy
    ldr w9, [x20, DEMO_COUNT]
    cmp w9, 100
    csel w9, w9, wzr, lo
    str w9, [x20, DEMO_COUNT]
#ifdef AUI_PLATFORM_ANDROIDIME
    strb wzr, [x20, DEMO_BYTES-1]
#endif
1:  mov x0, x19
    mov x1, x20
    bl aui_android_set_data
    b .Lignored
.Lbounds:
    ldp x9, x10, [x21]
    stp x9, x10, [x20, DEMO_CONTENT]
    b .Lignored
.Lsave_app:
#ifdef AUI_PLATFORM_ANDROIDIME
    bl .Lread_text
#endif
    mov w0, SAVE_BYTES
    bl malloc
    cbz x0, .Ldone
    mov x2, SAVE_BYTES
    str x2, [x21]
    add x1, x20, DEMO_COUNT
    bl memcpy
    b .Ldone
.Lfree_app:
#ifdef AUI_PLATFORM_ANDROIDIME
    bl .Lclose_editor
#endif
    mov x0, x20
    bl free
    mov x0, x19
    mov x1, xzr
    bl aui_android_set_data
    b .Lignored

/* Touch slop scales with the visual controls. Only a TAP may activate. */
.Linput:
    ldp x9, x10, [x21]
    ldr w11, [x21, 16]
    ldr w12, [x20, DEMO_BUTTON+12]
    lsr w12, w12, 3
    stp x9, x10, [sp]
    stp w11, w12, [sp, 16]
    add x0, x20, DEMO_CONTACTS
    mov w1, 8
    mov x2, sp
    add x3, sp, 32
    bl aui_touch
    cmp w0, 8
    b.ne .Lignored
    ldp w9, w10, [sp, 40]
    add x11, x20, DEMO_BUTTON
    bl .Linside
    cbz w0, .Lfield_tap
    ldr w9, [x20, DEMO_COUNT]
    add w9, w9, 1
    cmp w9, 100
    csel w9, w9, wzr, lo
    str w9, [x20, DEMO_COUNT]
    b .Lchanged
.Linside:
    ldp w12, w13, [x11]
    ldp w14, w15, [x11, 8]
    sub w12, w9, w12
    sub w13, w10, w13
    cmp w12, w14
    ccmp w13, w15, 2, lo
    cset w0, lo
    ret
.Lfield_tap:
#ifdef AUI_PLATFORM_ANDROIDIME
    add x11, x20, DEMO_FIELD
    bl .Linside
    cbz w0, .Lhide
    ldr x1, [x20, DEMO_EDITOR]
    mov x0, x19
    cbnz x1, 1f
    add x1, x20, DEMO_FIELD
    add x2, x20, DEMO_TEXT
    bl aui_android_ime_open
    str x0, [x20, DEMO_EDITOR]
    b .Lchanged
1:  mov w2, 1
    bl aui_android_ime_focus
    b .Lchanged
.Lhide:
    ldr x1, [x20, DEMO_EDITOR]
    cbz x1, .Lignored
    bl .Lread_text
    bl .Lclose_editor
    b .Lchanged
.Lread_text:
    ldr x1, [x20, DEMO_EDITOR]
    cbz x1, 1f
    mov x0, x19
    add x2, x20, DEMO_TEXT
    mov w3, TEXT_BYTES
    mov x4, xzr
    b aui_android_ime_read
1:  ret
.Lclose_editor:
    ldr x1, [x20, DEMO_EDITOR]
    cbz x1, 1f
    str xzr, [x20, DEMO_EDITOR]
    mov x0, x19
    b aui_android_ime_close
1:  ret
#endif
    b .Lignored

/* The centered canvas uses a 52 x 60 unit grid. Coordinate transforms are
 * computed from the system content bounds, not from a device-specific DPI. */
.macro color value
    mov w3, (\value & 65535)
    movk w3, ((\value >> 16) & 65535), lsl 16
.endm
.macro tile left,top,width,height,radius,fill
    mov w9, \left
    mov w10, \top
    madd w9, w9, w24, w25
    madd w10, w10, w24, w26
    mov w11, \width
    mov w12, \height
    mul w11, w11, w24
    mul w12, w12, w24
    stp w9, w10, [sp]
    stp w11, w12, [sp, 8]
    mov x0, x21
    mov x1, sp
    mov w2, \radius
    mul w2, w2, w24
    color \fill
    bl aui_round
.endm
.Lframe:
    ldp w27, w28, [x21, 8]
    str xzr, [sp]
    stp w27, w28, [sp, 8]
    mov x0, x21
    mov x1, sp
    mov w2, 0
    color 0xffedf2f8
    bl aui_round
    ldp w25, w26, [x20, DEMO_CONTENT]
    ldp w11, w12, [x20, DEMO_CONTENT+8]
    cmp w11, w27
    csel w11, w11, w27, lo
    cmp w12, w28
    csel w12, w12, w28, lo
    cmp w25, w11
    b.hs 1f
    cmp w26, w12
    b.hs 1f
    sub w27, w11, w25
    sub w28, w12, w26
    b 2f
1:  mov w25, 0
    mov w26, 0
2:  mov w9, 72
    udiv w9, w28, w9
    lsr w24, w27, 6
    cmp w24, w9
    csel w24, w24, w9, lo
    cbz w24, .Lignored
    mov w9, 52
    mov w10, 60
    msub w9, w9, w24, w27
    msub w10, w10, w24, w28
    add w25, w25, w9, lsr 1
    add w26, w26, w10, lsr 1
#ifdef AUI_PLATFORM_ANDROIDIME
    /* Text goes first, above the soft keyboard. Shift just the counter
     * card down. DEMO_FIELD remains in the same window coordinates as the
     * touch events. The editor adapter owns the dialog-to-window offset. */
    mov w9, 17
    madd w26, w9, w24, w26
#endif
    tile 0, 0, 52, 25, 4, 0xff132b46
    tile 4, 4, 4, 2, 1, 0xff54e5cf
    tile 9, 4, 8, 2, 1, 0xff477599
    /* The logotype and live counter use the same pixel grid. */
    mov w0, 10
    mov w1, 4
    mov w2, 11
    bl .Lglyph
    mov w0, 11
    mov w1, 11
    mov w2, 11
    bl .Lglyph
    mov w0, 12
    mov w1, 18
    mov w2, 11
    bl .Lglyph
    ldr w27, [x20, DEMO_COUNT]
    mov w9, 10
    udiv w0, w27, w9
    msub w27, w0, w9, w27
    mov w1, 35
    mov w2, 11
    bl .Lglyph
    mov w0, w27
    mov w1, 42
    mov w2, 11
    bl .Lglyph
#ifdef AUI_PLATFORM_ANDROIDIME
    mov w9, 17
    msub w26, w9, w24, w26
    tile 0, 0, 52, 13, 3, 0xffd2dfed
    tile 1, 1, 50, 11, 2, 0xfff8fafc
    ldp x9, x10, [sp]
    ldp x11, x12, [x20, DEMO_FIELD]
    stp x9, x10, [x20, DEMO_FIELD]
    ldr x1, [x20, DEMO_EDITOR]
    cbz x1, .Lhint
    cmp x9, x11
    ccmp x10, x12, 0, eq
    b.eq .Lbutton
    mov x0, x19
    add x2, x20, DEMO_FIELD
    bl aui_android_ime_layout
    b .Lbutton
.Lhint:
    /* A 中 character and a text insertion caret. The system editor draws
     * actual Unicode, composition, selection handles and the blinking caret. */
    tile 5, 4, 7, 5, 1, 0xff57728e
    tile 6, 5, 5, 3, 0, 0xfff8fafc
    tile 8, 3, 1, 8, 0, 0xff57728e
    tile 15, 3, 1, 7, 0, 0xff499aeb
.Lbutton:
#else
    tile 0, 29, 52, 13, 3, 0xffdae6f1
    tile 4, 34, 44, 3, 1, 0xffc1d3e4
    ldr w9, [x20, DEMO_COUNT]
    mov w10, 44
    mul w9, w9, w10
    mov w10, 99
    udiv w9, w9, w10
    mul w9, w9, w24
    str w9, [sp, 8]
    mov x0, x21
    mov x1, sp
    mov w2, w24
    color 0xff14ac9c
    bl aui_round
#endif
    tile 0, 46, 52, 14, 3, 0xff165aca
    ldp x9, x10, [sp]
    stp x9, x10, [x20, DEMO_BUTTON]
    tile 22, 52, 8, 2, 1, 0xffffffff
    tile 25, 49, 2, 8, 1, 0xffffffff
.Lignored:
    mov x0, xzr
    b .Ldone
.Lchanged:
    mov w0, 3
.Ldone:
    ldp x19, x20, [sp, 64]
    ldp x21, x22, [sp, 80]
    ldp x23, x24, [sp, 96]
    ldp x25, x26, [sp, 112]
    ldp x27, x28, [sp, 128]
    ldr x30, [sp, 144]
    add sp, sp, 160
    ret
endfunc aui_android_event

/* 5 x 7 glyph, high bit on the left. */
.Lglyph:
    sub sp, sp, 64
    stp x19, x20, [sp, 16]
    stp x22, x23, [sp, 32]
    stp x27, x30, [sp, 48]
    adrp x19, .Lfont
    add x19, x19, :lo12:.Lfont
    mov w9, 7
    madd x19, x0, x9, x19
    madd w20, w1, w24, w25
    madd w22, w2, w24, w26
    mov w23, 0
    stp w24, w24, [sp, 8]
1:  mov w27, 0
2:  ldrb w9, [x19, x23]
    lsl w9, w9, w27
    tbz w9, 4, 3f
    madd w9, w27, w24, w20
    stp w9, w22, [sp]
    mov x0, x21
    mov x1, sp
    mov w2, 0
    color 0xfff8fafc
    bl aui_round
3:  add w27, w27, 1
    cmp w27, 5
    b.lo 2b
    add w22, w22, w24
    add w23, w23, 1
    cmp w23, 7
    b.lo 1b
    ldp x19, x20, [sp, 16]
    ldp x22, x23, [sp, 32]
    ldp x27, x30, [sp, 48]
    add sp, sp, 64
    ret
.section .rodata
.Lfont:
    .byte 14,17,19,21,25,17,14
    .byte 4,12,4,4,4,4,14
    .byte 14,17,1,2,4,8,31
    .byte 30,1,1,14,1,1,30
    .byte 2,6,10,18,31,2,2
    .byte 31,16,16,30,1,1,30
    .byte 14,16,16,30,17,17,14
    .byte 31,1,2,4,8,8,8
    .byte 14,17,17,14,17,17,14
    .byte 14,17,17,15,1,1,14
    .byte 0,0,14,1,15,17,15
    .byte 17,17,17,17,17,17,14
    .byte 31,4,4,4,4,4,31
