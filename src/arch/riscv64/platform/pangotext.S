/* RV64GC LP64D. Keep all Cairo/Pango floating arguments in fa0..fa3. */
#include "../abi.inc"
.section .rodata
.Lsans: .asciz "sans"

.macro dimension base,offset
    lw t0, \offset(\base)
    addiw t0, t0, -1
    bgeu t0, t1, .Linvalid
.endm
function aui_text_measure
    beqz a2, .Linvalid
    mv a3, a1
    mv a1, a2
    mv a2, a0
    li a0, 0
    j .Llayout
endfunc aui_text_measure

function aui_label
    beqz a0, .Linvalid
    beqz a1, .Linvalid
    ld t0, 0(a0)
    beqz t0, .Linvalid
    li t1, 16384
    dimension a0, 8
    dimension a0, 12
    lw t0, 16(a0)
    lw t2, 8(a0)
    blt t0, t2, .Linvalid
    li t2, 0x20000000
    bgeu t0, t2, .Linvalid
    dimension a1, 8
    dimension a1, 12
.Llayout:
    beqz a2, .Linvalid
    beqz a3, .Linvalid
    li t1, 16384
    dimension a3, 8
    addi sp, sp, -96
    sd s0, 0(sp)
    sd s1, 8(sp)
    sd s2, 16(sp)
    sd s3, 24(sp)
    sd s4, 32(sp)
    sd s5, 40(sp)
    sd s6, 48(sp)
    sd s7, 56(sp)
    sd s8, 64(sp)
    sd ra, 72(sp)
    mv s0, a0
    mv s1, a1
    mv s2, a2
    mv s3, a3
    li s8, 0
    beqz s0, 1f
    lw a2, 8(s0)
    lw a3, 12(s0)
    lw a4, 16(s0)
    slliw a4, a4, 2
    ld a0, 0(s0)
    li a1, 0
    call cairo_image_surface_create_for_data
    j 2f
1:  li a1, 1
    li a2, 1
    call cairo_image_surface_create
2:  mv s4, a0
    call cairo_create
    mv s5, a0
    call cairo_status
    bnez a0, .Lcleanup
    mv a0, s5
    call pango_cairo_create_layout
    mv s6, a0
    call pango_font_description_new
    mv s7, a0
    ld a1, 0(s3)
    bnez a1, 3f
    lla a1, .Lsans
3:  call pango_font_description_set_family
    mv a0, s7
    lw t0, 8(s3)
    slliw t0, t0, 10
    fcvt.d.w fa0, t0
    call pango_font_description_set_absolute_size
    mv a0, s7
    lw a1, 12(s3)
    call pango_font_description_set_weight
    mv a0, s6
    mv a1, s7
    call pango_layout_set_font_description
    mv a0, s7
    call pango_font_description_free
    mv a0, s6
    li a1, 1
    call pango_layout_set_single_paragraph_mode
    mv a0, s6
    mv a1, s2
    li a2, -1
    call pango_layout_set_text
    beqz s0, .Lmeasure
    lw t0, 20(s3)
    andi t0, t0, 4
    beqz t0, .Lmeasure
    mv a0, s6
    lw a1, 8(s1)
    slliw a1, a1, 10
    call pango_layout_set_width
    mv a0, s6
    li a1, 3
    call pango_layout_set_ellipsize
.Lmeasure:
    mv a0, s6
    addi a1, sp, 80
    addi a2, sp, 84
    call pango_layout_get_pixel_size
    bnez s0, .Ldraw
    lw t0, 80(sp)
    lw t1, 84(sp)
    sw zero, 0(s1)
    sw zero, 4(s1)
    sw t0, 8(s1)
    sw t1, 12(s1)
    j .Lok
.Ldraw:
    mv a0, s5
    lw t0, 0(s1)
    lw t1, 4(s1)
    lw t2, 8(s1)
    lw t3, 12(s1)
    fcvt.d.w fa0, t0
    fcvt.d.w fa1, t1
    fcvt.d.w fa2, t2
    fcvt.d.w fa3, t3
    call cairo_rectangle
    mv a0, s5
    call cairo_clip
    lw t0, 0(s1)
    lw t1, 4(s1)
    lw t2, 8(s1)
    lw t3, 12(s1)
    lw t4, 80(sp)
    lw t5, 84(sp)
    subw t2, t2, t4
    subw t3, t3, t5
    lw t4, 20(s3)
    andi t5, t4, 2
    bnez t5, 4f
    sraiw t2, t2, 1
    andi t5, t4, 1
    bnez t5, 4f
    li t2, 0
4:  addw t0, t0, t2
    sraiw t3, t3, 1
    addw t1, t1, t3
    fcvt.d.w fa0, t0
    fcvt.d.w fa1, t1
    mv a0, s5
    call cairo_move_to
    li t0, 255
    fcvt.d.w fa4, t0
.macro channel reg,offset
    lbu t0, \offset(s3)
    fcvt.d.w \reg, t0
    fdiv.d \reg, \reg, fa4
.endm
    channel fa0, 18
    channel fa1, 17
    channel fa2, 16
    channel fa3, 19
    mv a0, s5
    call cairo_set_source_rgba
    mv a0, s5
    mv a1, s6
    call pango_cairo_show_layout
    mv a0, s4
    call cairo_surface_flush
    mv a0, s5
    call cairo_status
    bnez a0, .Lunref
.Lok:
    li s8, 1
.Lunref:
    mv a0, s6
    call g_object_unref
.Lcleanup:
    mv a0, s5
    call cairo_destroy
    mv a0, s4
    call cairo_surface_destroy
    mv a0, s8
    ld s0, 0(sp)
    ld s1, 8(sp)
    ld s2, 16(sp)
    ld s3, 24(sp)
    ld s4, 32(sp)
    ld s5, 40(sp)
    ld s6, 48(sp)
    ld s7, 56(sp)
    ld s8, 64(sp)
    ld ra, 72(sp)
    addi sp, sp, 96
    ret
.Linvalid:
    li a0, 0
    ret
endfunc aui_label
