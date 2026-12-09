#include "dataabi.inc"
internal aui_clip_selection
    data_save
    mv a1, a2
    call aui_offer_take
    mv s2, a0
    ld a0, FIELD(CLIP_OFFER)
    sd s2, FIELD(CLIP_OFFER)
    call aui_offer_drop
#ifdef AUI_PLATFORM_WLGROUP
    /* selection may precede enter. Delay the notification until focus. */
    lbu t0, FIELD(WG_KEY)
    beqz t0, 1f
.Lannounce:
#endif
    mv a0, s0
    li a1, 12
    call aui_queue_event
    beqz s2, 1f
    lw a1, 8(s2)
    andi a1, a1, 3
    snez a1, a1
    sw a1, 12(a0)
1:  data_done

internal aui_clip_dispose
    data_save
    sw zero, FIELD(CLIP_SERIAL)
    lw t0, FIELD(CLIP_READING)
    beqz t0, 1f
    sw zero, FIELD(CLIP_READING)
    li a1, 13
    call aui_queue_event
    li t0, -6
    sw t0, 12(a0)
1:  ld a0, FIELD(CLIP_OFFER)
    sd zero, FIELD(CLIP_OFFER)
    call aui_offer_drop
    ld a0, FIELD(CLIP_SOURCE)
    sd zero, FIELD(CLIP_SOURCE)
    call aui_source_drop
    data_done

function aui_clipboard_set
    beqz a0, .Lreturn
    beqz a2, .Lnone
    li t0, 4096
    add t0, a0, t0
    lw t1, CLIP_SERIAL-4096(t0)
    bne a2, t1, .Lnone
    ld t1, DATA_DEVICE-4096(t0)
    beqz t1, .Lnone
    data_save
    mv s2, a2
    li s3, 0
    sd zero, 0(sp)
    beqz a1, 1f
    li a2, 1
    call aui_source_make
    bltz a0, 2f
    mv s3, a0
    ld a0, 0(a0)
    sd a0, 0(sp)
1:  sw s2, 8(sp)
    ld a0, FIELD(DATA_DEVICE)
    data_req 1
    ld a0, FIELD(CLIP_SOURCE)
    sd s3, FIELD(CLIP_SOURCE)
    call aui_source_drop
    li a0, 1
2:  data_done
.Lnone:
    li a0, 0
.Lreturn:
    ret
endfunc aui_clipboard_set

function aui_clipboard_request
    beqz a0, .Lreturn
    li t0, 4096
    add t0, a0, t0
#ifdef AUI_PLATFORM_WLGROUP
    lbu t1, WG_KEY-4096(t0)
    beqz t1, .Lnone
#endif
    ld a1, CLIP_OFFER-4096(t0)
    beqz a1, .Lnone
    lw a2, 8(a1)
    andi a2, a2, 3
    beqz a2, .Lnone
    lw t1, CLIP_READING-4096(t0)
    bnez t1, .Lbusy
    data_save
    andi t1, a2, 1
    beqz t1, 1f
    li a2, 1
1:  li a3, 13
    call aui_offer_receive
    blez a0, 2f
    li t0, 1
    sw t0, FIELD(CLIP_READING)
2:  data_done
.Lbusy:
    li a0, -5
    ret
endfunc aui_clipboard_request

#ifdef AUI_PLATFORM_WLGROUP
internal aui_clip_focus
    li t0, 4096
    add t0, a0, t0
    ld t1, CLIP_OFFER-4096(t0)
    beqz t1, .Lreturn
    data_save
    mv s2, t1
    j .Lannounce
#endif
internal aui_clip_blur
    li t0, 4096
    add t0, a0, t0
    sw zero, CLIP_SERIAL-4096(t0)
    ld t1, CLIP_OFFER-4096(t0)
    beqz t1, .Lreturn
#ifdef AUI_PLATFORM_WLGROUP
    /* Same-client focus changes do not guarantee a fresh selection. */
    data_save
    ld t0, FIELD(WG_PARENT)
    ld t2, FIELD(WG_CHILD)
    or t0, t0, t2
    beqz t0, 1f
    ld t0, KEYDEV(s0)
    bnez t0, 2f
1:  sd zero, FIELD(CLIP_OFFER)
    mv a0, t1
    call aui_offer_drop
2:  li s2, 0
    j .Lannounce
#else
    li a2, 0
    tail aui_clip_selection
#endif
#ifndef AUI_PLATFORM_WLKEYBOARD
.section .data.rel.ro,"aw"
.balign 8
internal aui_clip_listener
#ifdef AUI_PLATFORM_WLGROUP
    .quad .LcloseMap,.LclipEnter,.LclipLeave,.Lreturn,.Lreturn
.text
.LclipEnter:
    ld t0, SURF(a0)
    xor t0, t0, a3
    seqz t0, t0
    li t1, WG_KEY
    add t1, t1, a0
    sb t0, 0(t1)
    bnez t0, aui_clip_focus
    ret
.LclipLeave:
    ld t0, SURF(a0)
    bne t0, a3, .Lreturn
    li t1, WG_KEY
    add t1, t1, a0
    sb zero, 0(t1)
    tail aui_clip_blur
#else
    .quad .LcloseMap,.Lreturn,aui_clip_blur,.Lreturn,.Lreturn
#endif
.text
.LcloseMap:
    mv a0, a3
    tail close
#endif
