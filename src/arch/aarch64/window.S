#include "abi.inc"
#if !defined(AUI_SELECT) || defined(AUI_USE_FOCUS)
function aui_focus_next
    cbz x0, 2f
    mov w3, 1
    cmp w2, 0
    cneg w3, w3, ne
    csetm w4, eq
    cmp w1, 63
    csel w1, w1, w4, ls
1:  add w1, w1, w3
    and w1, w1, 63
    lsr x4, x0, x1
    tbz x4, 0, 1b
    mov w0, w1
    ret
2:  mov w0, -1
    ret
endfunc aui_focus_next
#endif

#if !defined(AUI_SELECT) || defined(AUI_USE_HIT)
function aui_hit
    cmp w1, 0
    b.le 3f
    add x4, x0, w1, uxtw 4
1:  ldp w5, w6, [x4, -16]!
    ldp w7, w8, [x4, 8]
    sub w5, w2, w5
    sub w6, w3, w6
    cmp w5, w7
    ccmp w6, w8, 2, lo
    b.lo 2f
    subs w1, w1, 1
    b.ne 1b
2:  mov w0, w1
    ret
3:  mov w0, 0
    ret
endfunc aui_hit
#endif

#if !defined(AUI_SELECT) || defined(AUI_USE_FRAME)
function aui_frame_hit
    ldp w3, w4, [x0]
    cmp w1, w3
    ccmp w2, w4, 2, lo
    b.hs .Lclient
    ldr w5, [x0, 8]
    sub w3, w3, w5
    sub w4, w4, w5
    /* North is 3 + right - left, south is 7 - right + left. */
    cmp w1, w5
    cset w6, lo
    cmp w1, w3
    cset w7, hs
    sub w8, w7, w6
    cmp w2, w5
    b.lo .Lnorth
    cmp w2, w4
    b.hs .Lsouth
    cbnz w6, .Lwest
    cbnz w7, .Least
    ldp w3, w4, [x0, 12]
    cmp w1, w3
    ccmp w2, w4, 2, lo
    cset w0, lo
    ret
.Lnorth:
    add w0, w8, 3
    ret
.Lsouth:
    mov w0, 7
    sub w0, w0, w8
    ret
.Lwest:
    mov w0, 9
    ret
.Least:
    mov w0, 5
    ret
.Lclient:
    mov w0, 0
    ret
endfunc aui_frame_hit
#endif

#if !defined(AUI_SELECT) || defined(AUI_USE_CAPTION)
function aui_caption_layout
    ldp w2, w3, [x0]
    ldp w4, w5, [x0, 8]
    ldp w6, w7, [x0, 16]
    mov w0, 3
1:  sub w2, w2, w4
    stp w2, w3, [x1]
    stp w4, w5, [x1, 8]
    add x1, x1, 16
    subs w0, w0, 1
    b.ne 1b
    cmp w6, 0
    b.le 2f
    sub w2, w2, w7
    sub w2, w2, w6
    stp w2, w3, [x1]
    stp w6, w5, [x1, 8]
    mov w0, 4
    ret
2:  stp xzr, xzr, [x1]
    mov w0, 3
    ret
endfunc aui_caption_layout
#endif
