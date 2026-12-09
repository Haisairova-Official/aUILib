#include "abi.inc"

#if !defined(AUI_SELECT) || defined(AUI_USE_ANIMATE)
/* Smoothstep t²(3-2t), with each operation rounded separately. */
function aui_animate
    cbz x0, .Lzero
    cmp w1, #0
    csel w1, w1, wzr, gt
    mov w4, #1000
    cmp w1, w4
    csel w1, w1, w4, lt
    ldp w4, w5, [x0, #4]
    cmp w5, w1
    b.eq .Ladvance
    ldr w4, [x0]
    stp w4, w1, [x0, #4]
    str wzr, [x0, #12]
.Ladvance:
    cmp w4, w1
    b.eq .Lfinish
    ldr w5, [x0, #12]
    add x5, x5, w2, uxtw
    cmp x5, w3, uxtw
    b.hs .Lfinish
    str w5, [x0, #12]
    ucvtf d0, w5
    ucvtf d1, w3
    fdiv d0, d0, d1
    fmul d1, d0, d0
    fadd d0, d0, d0
    fmov d2, #3.0
    fsub d0, d2, d0
    fmul d1, d1, d0
    sub w1, w1, w4
    scvtf d0, w1
    fmul d0, d0, d1
    fcvtns w1, d0
    add w1, w1, w4
    str w1, [x0]
    mov w0, #1
    ret
.Lfinish:
    stp w1, w1, [x0]
    str w3, [x0, #12]
.Lzero:
    mov w0, #0
    ret
endfunc aui_animate
#endif

#if !defined(AUI_SELECT) || defined(AUI_USE_CROSSFADE)
function aui_crossfade
    cbz x0, .Lfade_done
    cbz x1, .Lfade_done
    cmp w2, #0
    b.le .Lfade_done
    cmp w3, #0
    b.le .Lfade_done
    mov w4, #256
    cmp w3, w4
    csel w3, w3, w4, lt
    sub w4, w4, w3
    mov x7, #0x0080008000800080
.Lfade:
    ldr w5, [x0]
    ldr w6, [x1], #4
    orr x5, x5, x5, lsl #24
    orr x6, x6, x6, lsl #24
    and x5, x5, #0x00ff00ff00ff00ff
    and x6, x6, #0x00ff00ff00ff00ff
    madd x5, x5, x4, x7
    madd x5, x6, x3, x5
    lsr x5, x5, #8
    and x5, x5, #0x00ff00ff00ff00ff
    orr x5, x5, x5, lsr #24
    str w5, [x0], #4
    subs w2, w2, #1
    b.ne .Lfade
.Lfade_done:
    ret
endfunc aui_crossfade
#endif

#if !defined(AUI_SELECT) || defined(AUI_USE_MATTE)
function aui_matte
    cbz x0, .Lmatte_done
    cbz x1, .Lmatte_done
    cmp w2, #0
    b.le .Lmatte_done
.Lmatte:
    ldr w3, [x0]
    ldr w4, [x1], #4
    mov w5, #255
    .irp shift, 0,8,16
        ubfx w6, w3, #\shift, #8
        ubfx w7, w4, #\shift, #8
        sub w6, w6, w7
        cmp w5, w6
        csel w5, w5, w6, lt
    .endr
    cmp w5, #0
    csel w5, w5, wzr, gt
    orr w4, w4, #0xff000000
    eor w4, w4, w5, lsl #24
    str w4, [x0], #4
    subs w2, w2, #1
    b.ne .Lmatte
.Lmatte_done:
    ret
endfunc aui_matte
#endif
