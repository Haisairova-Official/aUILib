/* AAPCS64. Coordinates and RGBA use the separate FP argument bank. */
#include "../abi.inc"
.section .rodata
.Lsans: .asciz "sans"

.macro dimension base,offset
    ldr w8, [\base, \offset]
    sub w8, w8, 1
    cmp w8, w9
    b.hs .Linvalid
.endm
function aui_text_measure
    cbz x2, .Linvalid
    mov x3, x1
    mov x1, x2
    mov x2, x0
    mov x0, xzr
    b .Llayout
endfunc aui_text_measure

function aui_label
    cbz x0, .Linvalid
    cbz x1, .Linvalid
    ldr x8, [x0]
    cbz x8, .Linvalid
    mov w9, 16384
    dimension x0, 8
    dimension x0, 12
    ldr w8, [x0, 16]
    ldr w10, [x0, 8]
    cmp w8, w10
    b.lt .Linvalid
    mov w10, 0x20000000
    cmp w8, w10
    b.hs .Linvalid
    dimension x1, 8
    dimension x1, 12
.Llayout:
    cbz x2, .Linvalid
    cbz x3, .Linvalid
    mov w9, 16384
    dimension x3, 8
    stp x19, x20, [sp, -96]!
    stp x21, x22, [sp, 16]
    stp x23, x24, [sp, 32]
    stp x25, x26, [sp, 48]
    stp x27, x30, [sp, 64]
    mov x19, x0
    mov x20, x1
    mov x21, x2
    mov x22, x3
    mov w27, 0
    cbz x19, 1f
    ldp w2, w3, [x19, 8]
    ldr w4, [x19, 16]
    lsl w4, w4, 2
    ldr x0, [x19]
    mov w1, 0
    bl cairo_image_surface_create_for_data
    b 2f
1:  mov w1, 1
    mov w2, 1
    bl cairo_image_surface_create
2:  mov x23, x0
    bl cairo_create
    mov x24, x0
    bl cairo_status
    cbnz w0, .Lcleanup
    mov x0, x24
    bl pango_cairo_create_layout
    mov x25, x0
    bl pango_font_description_new
    mov x26, x0
    ldr x1, [x22]
    cbnz x1, 3f
    adrp x1, .Lsans
    add x1, x1, :lo12:.Lsans
3:  bl pango_font_description_set_family
    mov x0, x26
    ldr w8, [x22, 8]
    lsl w8, w8, 10
    scvtf d0, w8
    bl pango_font_description_set_absolute_size
    mov x0, x26
    ldr w1, [x22, 12]
    bl pango_font_description_set_weight
    mov x0, x25
    mov x1, x26
    bl pango_layout_set_font_description
    mov x0, x26
    bl pango_font_description_free
    mov x0, x25
    mov w1, 1
    bl pango_layout_set_single_paragraph_mode
    mov x0, x25
    mov x1, x21
    mov w2, -1
    bl pango_layout_set_text
    cbz x19, .Lmeasure
    ldr w8, [x22, 20]
    tbz w8, 2, .Lmeasure
    mov x0, x25
    ldr w1, [x20, 8]
    lsl w1, w1, 10
    bl pango_layout_set_width
    mov x0, x25
    mov w1, 3
    bl pango_layout_set_ellipsize
.Lmeasure:
    mov x0, x25
    add x1, sp, 80
    add x2, sp, 84
    bl pango_layout_get_pixel_size
    cbnz x19, .Ldraw
    ldr x8, [sp, 80]
    stp xzr, x8, [x20]
    b .Lok
.Ldraw:
    mov x0, x24
    ldp w8, w9, [x20]
    ldp w10, w11, [x20, 8]
    scvtf d0, w8
    scvtf d1, w9
    scvtf d2, w10
    scvtf d3, w11
    bl cairo_rectangle
    mov x0, x24
    bl cairo_clip
    ldp w8, w9, [x20]
    ldp w10, w11, [x20, 8]
    ldp w12, w13, [sp, 80]
    sub w10, w10, w12
    sub w11, w11, w13
    ldr w12, [x22, 20]
    tbnz w12, 1, 4f
    asr w10, w10, 1
    tbnz w12, 0, 4f
    mov w10, 0
4:  add w8, w8, w10
    add w9, w9, w11, asr 1
    scvtf d0, w8
    scvtf d1, w9
    mov x0, x24
    bl cairo_move_to
    mov w8, 255
    ucvtf d4, w8
.macro channel reg,offset
    ldrb w8, [x22, \offset]
    ucvtf \reg, w8
    fdiv \reg, \reg, d4
.endm
    channel d0, 18
    channel d1, 17
    channel d2, 16
    channel d3, 19
    mov x0, x24
    bl cairo_set_source_rgba
    mov x0, x24
    mov x1, x25
    bl pango_cairo_show_layout
    mov x0, x23
    bl cairo_surface_flush
    mov x0, x24
    bl cairo_status
    cbnz w0, .Lunref
.Lok:
    mov w27, 1
.Lunref:
    mov x0, x25
    bl g_object_unref
.Lcleanup:
    mov x0, x24
    bl cairo_destroy
    mov x0, x23
    bl cairo_surface_destroy
    mov w0, w27
    ldp x27, x30, [sp, 64]
    ldp x25, x26, [sp, 48]
    ldp x23, x24, [sp, 32]
    ldp x21, x22, [sp, 16]
    ldp x19, x20, [sp], 96
    ret
.Linvalid:
    mov w0, 0
    ret
endfunc aui_label
