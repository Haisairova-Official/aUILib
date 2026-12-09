#include "abi.inc"
#if !defined(AUI_SELECT) || defined(AUI_USE_LEGACY)
function aui_event
    mov w4, 96
    aui_tail aui_event_dpi
endfunc aui_event
#endif

/* x0 state, x1 controls, w2 count, x3 event, w4 DPI.
 * w5 key, w6 one-based target, x7 selected control, w8 kind. */
function aui_event_dpi
    cbz x0, .Lnone
    cbz x1, .Lempty
    cmp w2, 0
    b.le .Lempty
    cbz x3, .Lnone
    ldr w5, [x3, 12]
    cbnz w5, .Lkey
    mov w6, w2
    mov w9, 24
    madd x7, x6, x9, x1
    ldp w10, w11, [x3]
.Lhit:
    sub x7, x7, 24
    ldp w12, w13, [x7]
    ldp w14, w15, [x7, 8]
    subs w12, w10, w12
    b.mi .Lmiss
    cmp w12, w14
    b.ge .Lmiss
    subs w13, w11, w13
    b.mi .Lmiss
    cmp w13, w15
    b.lt .Lpointer
.Lmiss:
    subs w6, w6, 1
    b.ne .Lhit
.Lpointer:
    str w6, [x0]
    ldr w9, [x3, 8]
    cbz w9, .Lrelease
    ldr w9, [x0, 12]
    cbnz w9, 1f
    stp w6, w6, [x0, 4]
    mov w9, 1
    str w9, [x0, 12]
1:
#if !defined(AUI_SELECT) || defined(AUI_USE_SLIDER)
    ldr w6, [x0, 4]
    b .Ltarget
#else
    b .Lnone
#endif
.Lrelease:
    ldr w6, [x0, 4]
    str wzr, [x0, 4]
    str wzr, [x0, 12]
    b .Ltarget
.Lkey:
    ldr w6, [x0, 8]
    cmp w5, 9
    b.eq .Lforward
    cmn w5, 9
    b.eq .Lback
.Ltarget:
    sub w9, w6, 1
    cmp w9, w2
    b.hs .Lnone
    mov w10, 24
    madd x7, x9, x10, x1
    ldr w8, [x7, 16]
#if !defined(AUI_SELECT) || defined(AUI_USE_SLIDER)
    cmp w8, 3
    b.eq .Lslider
#endif
    cbnz w5, .Lpress
    ldr w9, [x0, 12]
    cbnz w9, .Lnone
    ldr w9, [x0]
    cmp w6, w9
    b.ne .Lnone
    b .Lactivate
.Lpress:
    cmp w5, 13
    b.eq .Lactivate
    cmp w5, 32
    b.ne .Lnone
.Lactivate:
    cmp w8, 1
    b.eq .Lchanged
#if !defined(AUI_SELECT) || defined(AUI_USE_RADIO)
    cmp w8, 5
    b.ne 3f
    ldr w9, [x7, 20]
    cbnz w9, .Lnone
    mov x9, x7
1:  cmp x9, x1
    b.eq 2f
    ldur w10, [x9, -8]
    cmp w10, 5
    b.ne 2f
    sub x9, x9, 24
    b 1b
2:  mov w10, 24
    umaddl x11, w2, w10, x1
4:  str wzr, [x9, 20]
    add x9, x9, 24
    cmp x9, x11
    b.hs 5f
    ldr w10, [x9, 16]
    cmp w10, 5
    b.eq 4b
5:  mov w9, 1
    str w9, [x7, 20]
    b .Lchanged
3:
#endif
#if !defined(AUI_SELECT) || defined(AUI_USE_SWITCH)
    cmp w8, 2
    b.eq .Ltoggle
#endif
#if !defined(AUI_SELECT) || defined(AUI_USE_CHECKBOX)
    cmp w8, 4
    b.eq .Ltoggle
#endif
    b .Lnone
#if !defined(AUI_SELECT) || defined(AUI_USE_SWITCH) || defined(AUI_USE_CHECKBOX)
.Ltoggle:
    ldr w9, [x7, 20]
    eor w9, w9, 1
    str w9, [x7, 20]
#endif
.Lchanged:
    mov w0, w6
    ret
#if !defined(AUI_SELECT) || defined(AUI_USE_SLIDER)
.Lslider:
    ldr w12, [x7, 20]
    mov w13, 100
    cbz w5, .Ldrag
    cmp w5, 37
    b.eq .Lleft
    cmp w5, 39
    b.ne .Lnone
    add w9, w12, 5
    cmp w9, w13
    csel w9, w9, w13, lt
    b .Lstore
.Lleft:
    subs w9, w12, 5
    csel w9, w9, wzr, pl
    b .Lstore
.Ldrag:
    mov w9, 48
    cmp w4, w9
    csel w4, w9, w4, lt
    mov w10, 768
    cmp w4, w10
    csel w4, w10, w4, gt
    add w10, w4, w4, lsl 3
    add w10, w10, w9
    mov w9, 96
    udiv w10, w10, w9
    ldr w11, [x7, 8]
    subs w11, w11, w10, lsl 1
    b.le .Lnone
    ldr w9, [x3]
    ldr w14, [x7]
    sub w9, w9, w14
    sub w9, w9, w10
    cmp w9, 0
    csel w9, wzr, w9, le
    cmp w9, w11
    b.ge .Lmax
    lsr w10, w11, 1
    madd w9, w9, w13, w10
    udiv w9, w9, w11
    b .Lstore
.Lmax:
    mov w9, w13
.Lstore:
    cmp w9, w12
    b.eq .Lnone
    str w9, [x7, 20]
    b .Lchanged
#endif
.Lforward:
    add w6, w6, 1
    cmp w6, w2
    mov w9, 1
    csel w6, w6, w9, ls
    b .Lfocus
.Lback:
    subs w6, w6, 1
    csel w6, w2, w6, le
.Lfocus:
    str w6, [x0, 8]
    str wzr, [x0]
    b .Lnone
.Lempty:
    stp wzr, wzr, [x0]
    stp wzr, wzr, [x0, 8]
.Lnone:
    mov w0, 0
    ret
endfunc aui_event_dpi
