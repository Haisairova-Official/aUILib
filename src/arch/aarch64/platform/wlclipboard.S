#include "dataabi.inc"
/* The focus-scoped incoming offer and our own source have independent lives. */
internal aui_clip_selection
    data_save
    mov x1, x2
    bl aui_offer_take
    mov x20, x0
    ldr x0, [x19, CLIP_OFFER]
    str x20, [x19, CLIP_OFFER]
    bl aui_offer_drop
#ifdef AUI_PLATFORM_WLGROUP
    /* selection may precede enter. Delay the notification until focus. */
    mov x1, WG_KEY
    ldrb w1, [x19, x1]
    cbz w1, 1f
.Lannounce:
#endif
    mov x0, x19
    mov w1, 12
    bl aui_queue_event
    cbz x20, 1f
    ldr w1, [x20, 8]
    tst w1, 3
    cset w1, ne
    str w1, [x0, 12]
1:  data_done

internal aui_clip_dispose
    data_save
    str wzr, [x19, CLIP_SERIAL]
    ldr w1, [x19, CLIP_READING]
    cbz w1, 1f
    str wzr, [x19, CLIP_READING]
    mov w1, 13
    bl aui_queue_event
    mov w1, -6
    str w1, [x0, 12]
1:  ldr x0, [x19, CLIP_OFFER]
    str xzr, [x19, CLIP_OFFER]
    bl aui_offer_drop
    ldr x0, [x19, CLIP_SOURCE]
    str xzr, [x19, CLIP_SOURCE]
    bl aui_source_drop
    data_done

function aui_clipboard_set
    cbz x0, .Lreturn
    cbz w2, .Lnone
    ldr w3, [x0, CLIP_SERIAL]
    cmp w2, w3
    b.ne .Lnone
    ldr x3, [x0, DATA_DEVICE]
    cbz x3, .Lnone
    data_save
    mov w20, w2
    mov x21, xzr
    str xzr, [sp]
    cbz x1, 1f
    mov w2, 1
    bl aui_source_make
    tbnz x0, 63, 2f
    mov x21, x0
    ldr x0, [x0]
    str x0, [sp]
1:  str w20, [sp, 8]
    ldr x0, [x19, DATA_DEVICE]
    data_req 1
    ldr x0, [x19, CLIP_SOURCE]
    str x21, [x19, CLIP_SOURCE]
    bl aui_source_drop
    mov w0, 1
2:  data_done
.Lnone:
    mov w0, 0
.Lreturn:
    ret
endfunc aui_clipboard_set

function aui_clipboard_request
    cbz x0, .Lreturn
#ifdef AUI_PLATFORM_WLGROUP
    mov x1, WG_KEY
    ldrb w1, [x0, x1]
    cbz w1, .Lnone
#endif
    ldr x1, [x0, CLIP_OFFER]
    cbz x1, .Lnone
    ldr w2, [x1, 8]
    ands w2, w2, 3
    b.eq .Lnone
    ldr w3, [x0, CLIP_READING]
    cbnz w3, .Lbusy
    data_save
    tbz w2, 0, 1f
    mov w2, 1
1:  mov w3, 13
    bl aui_offer_receive
    cmp w0, 0
    b.le 2f
    mov w1, 1
    str w1, [x19, CLIP_READING]
2:  data_done
.Lbusy:
    mov w0, -5
    ret
endfunc aui_clipboard_request

#ifdef AUI_PLATFORM_WLGROUP
internal aui_clip_focus
    ldr x1, [x0, CLIP_OFFER]
    cbz x1, .Lreturn
    data_save
    mov x20, x1
    b .Lannounce
#endif
internal aui_clip_blur
    str wzr, [x0, CLIP_SERIAL]
    ldr x2, [x0, CLIP_OFFER]
    cbz x2, .Lreturn
#ifdef AUI_PLATFORM_WLGROUP
    /* Same-client focus changes do not guarantee a fresh selection. */
    data_save
    ldr x1, [x19, WG_PARENT]
    ldr x3, [x19, WG_CHILD]
    orr x1, x1, x3
    cbz x1, 1f
    ldr x1, [x19, KEYDEV]
    cbnz x1, 2f
1:  str xzr, [x19, CLIP_OFFER]
    mov x0, x2
    bl aui_offer_drop
2:  mov x20, xzr
    b .Lannounce
#else
    mov x2, xzr
    b aui_clip_selection
#endif
#ifndef AUI_PLATFORM_WLKEYBOARD
.section .data.rel.ro,"aw"
.balign 8
internal aui_clip_listener
#ifdef AUI_PLATFORM_WLGROUP
    .quad .LcloseMap,.LclipEnter,.LclipLeave,.Lreturn,.Lreturn
.text
.LclipEnter:
    ldr x1, [x0, SURF]
    cmp x1, x3
    cset w1, eq
    mov x2, WG_KEY
    strb w1, [x0, x2]
    b.eq aui_clip_focus
    ret
.LclipLeave:
    ldr x1, [x0, SURF]
    cmp x1, x3
    b.ne .Lreturn
    mov x2, WG_KEY
    strb wzr, [x0, x2]
    b aui_clip_blur
#else
    .quad .LcloseMap,.Lreturn,aui_clip_blur,.Lreturn,.Lreturn
#endif
.text
.LcloseMap:
    mov w0, w3
    b close
#endif
