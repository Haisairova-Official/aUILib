/* COPY only. Keep the current hover offer separate from an accepted
 * transfer so a new enter or leave cannot discard an in-flight packet. */
#include "dataabi.inc"

function aui_drag_target
    cbz x0, .Lret
    cmp w1, 3
    b.hi .Linvalid
    str w1, [x0, DRAG_ACCEPT]
    ldr x1, [x0, DATA_DEVICE]
    cmp x1, 0
    cset w0, ne
.Lret:
    ret
.Linvalid:
    mov w0, -1
    ret
endfunc aui_drag_target

function aui_drag_start
    cbz x0, .Lret
    cbz w3, .Lnone
    ldr w4, [x0, SERIAL]
    cmp w4, w3
    b.ne .Lnone
    ldr x4, [x0, DATA_DEVICE]
    cbz x4, .Lnone
    cbz x2, .Linvalid
    sub w4, w1, 1
    cmp w4, 1
    b.hi .Linvalid
    data_save
    mov w20, w3
    mov w21, w1
    mov x22, x2
    ldr x0, [x19, DRAG_SRC]
    cbz x0, 1f
    ldr w1, [x19, DATA_VER]
    cmp w1, 3
    b.hs .Lbusy
    str xzr, [x19, DRAG_SRC]
    bl aui_source_drop
1:  mov x0, x19
    mov x1, x22
    mov w2, 1
    cmp w21, 1
    b.eq 2f
    mov w2, 4
2:  bl aui_source_make
    tbnz x0, 63, .Lend
    str x0, [x19, DRAG_SRC]
    ldr x23, [x0]
    ldr w1, [x19, DATA_VER]
    cmp w1, 3
    b.lo 3f
    mov w1, 1
    str w1, [sp]
    mov x0, x23
    data_req 2
3:  ldr x1, [x19, SURF]
    stp x23, x1, [sp]
    stp xzr, x20, [sp, 16]
    ldr x0, [x19, DATA_DEVICE]
    data_req 0
    str wzr, [x19, SERIAL]
    mov w0, 1
    b .Lend
.Lbusy:
    mov w0, -5
.Lend:
    data_done
.Lnone:
    mov w0, 0
    ret
endfunc aui_drag_start

internal aui_drag_performed
internal aui_drag_action
    ret
internal aui_drag_cancel
    mov w1, 19
    b .Lterminal
internal aui_drag_finished
    mov w1, 18
.Lterminal:
    data_save
    ldr x0, [x19, 8]
    ldr x2, [x0, DRAG_SRC]
    cmp x2, x19
    b.ne 1f
    str xzr, [x0, DRAG_SRC]
    bl aui_queue_event
    ldr w1, [x19, 20]
    cmp w1, 4
    cset w1, eq
    add w1, w1, 1
    str w1, [x0, 16]
1:  mov x0, x19
    bl aui_source_drop
    data_done

/* Signed 24.8 logical coordinates, scale expressed in 120ths. */
.Lxy:
    ldr w1, [x19, SCALE]
    smull x4, w4, w1
    smull x5, w5, w1
    mov x1, 30720
    sdiv x4, x4, x1
    sdiv x5, x5, x1
    str w4, [x19, DRAG_POS]
    str w5, [x19, DRAG_POS+4]
    ret

internal aui_drag_enter
    data_save
    mov x20, x6
#ifdef AUI_PLATFORM_WLGROUP
    ldr x1, [x19, SURF]
    cmp x1, x3
    b.eq 9f
    str wzr, [x19, DRAG_ACTIVE]
    ldr x0, [x19, DRAG_OFFER]
    str xzr, [x19, DRAG_OFFER]
    bl aui_offer_drop
    mov x0, x19
    mov x1, x20
    bl aui_offer_take
    bl aui_offer_drop
    b .LdragDone
9:
#endif
    str w2, [x19, DRAG_ENTER_SERIAL]
    bl .Lxy
    ldr x0, [x19, DRAG_OFFER]
    bl aui_offer_drop
    mov x0, x19
    mov x1, x20
    bl aui_offer_take
    mov x20, x0
    str x0, [x19, DRAG_OFFER]
    str xzr, [x19, DRAG_MASK]
    mov w1, 1
    str w1, [x19, DRAG_ACTIVE]
    cbz x0, .Lreport
    ldr w1, [x20, 8]
    tst w1, 3
    cset w2, ne
    and w1, w1, 4
    orr w1, w2, w1, lsr 1
    str w1, [x19, DRAG_MASK]
    ldr w2, [x19, DRAG_ACCEPT]
    and w1, w1, w2
    ldr x2, [x19, DRAG_INFLIGHT]
    cmp x2, 0
    csel w1, w1, wzr, eq
    cmp w1, 3
    mov w2, 2
    csel w1, w2, w1, eq
    str w1, [x19, DRAG_FORMAT]
    mov x21, xzr
    cbz w1, .Laccept
    ldr w1, [x19, DATA_VER]
    cmp w1, 3
    b.lo 1f
    mov x1, 1
    stp x1, x1, [sp]
    ldr x0, [x20]
    data_req 4
1:  bl .Lformat
    bl aui_mime_name
    mov x21, x0
.Laccept:
    ldr w1, [x19, DRAG_ENTER_SERIAL]
    stp x1, x21, [sp]
    ldr x0, [x20]
    data_req 0
.Lreport:
    mov w1, 14
    bl .Lhover
.LdragDone:
    data_done
.Lformat:
    mov w0, 4
    ldr w1, [x19, DRAG_FORMAT]
    cmp w1, 2
    b.eq .Lret
    ldr w1, [x20, 8]
    and w1, w1, 1
    mov w0, 2
    sub w0, w0, w1
    ret

internal aui_drag_motion
    ldr w1, [x0, DRAG_ACTIVE]
    cbz w1, .Lret
    data_save
    mov w5, w4
    mov w4, w3
    bl .Lxy
    mov w1, 15
    bl .Lhover
    b .LdragDone
.Lhover:
    str x30, [sp, -16]!
    mov x0, x19
    bl aui_queue_event
    ldr w1, [x19, DRAG_POS]
    ldr w2, [x19, DRAG_POS+4]
    stp w1, w2, [x0, 4]
    ldr w1, [x19, DRAG_MASK]
    ldr w2, [x19, DRAG_FORMAT]
    stp w2, w1, [x0, 12]
    ldr w1, [x19, DRAG_ENTER_SERIAL]
    str w1, [x0, 28]
    ldr x30, [sp], 16
    ret

internal aui_drag_leave
    ldr w1, [x0, DRAG_ACTIVE]
    cbz w1, .Lret
    data_save
    str wzr, [x19, DRAG_ACTIVE]
    mov w1, 16
    bl .Lhover
    ldr x0, [x19, DRAG_OFFER]
    str xzr, [x19, DRAG_OFFER]
    bl aui_offer_drop
    b .LdragDone

internal aui_drag_drop
    data_save
    str wzr, [x19, DRAG_ACTIVE]
    ldr x20, [x19, DRAG_OFFER]
    str xzr, [x19, DRAG_OFFER]
    cbz x20, .LdragDone
    ldr w1, [x19, DRAG_FORMAT]
    cbz w1, 3f
    str x20, [x19, DRAG_INFLIGHT]
    ldr x0, [x19, DRAG_POS]
    str x0, [x19, DROP_POS]
    str w1, [x19, DROP_FORMAT]
    mov w21, -6
    ldr w1, [x19, DATA_VER]
    cmp w1, 3
    b.lo 1f
    ldr w1, [x20, 16]
    cmp w1, 1
    b.ne 2f
1:  bl .Lformat
    mov w2, w0
    mov x0, x19
    mov x1, x20
    mov w3, 17
    bl aui_offer_receive
    cmp w0, 0
    b.gt .LdragDone
    mov w21, w0
2:  mov x0, x19
    mov w1, 17
    mov w2, w21
    mov x3, xzr
    bl aui_drag_received
    b .LdragDone
3:  mov x0, x20
    bl aui_offer_drop
    b .LdragDone

internal aui_drag_received
    data_save
    mov w21, w2
    mov x22, x3
    ldr x20, [x19, DRAG_INFLIGHT]
    str xzr, [x19, DRAG_INFLIGHT]
    cbz x20, .Lorphan
    cmp w21, 1
    b.ne 1f
    ldr w1, [x19, DATA_VER]
    cmp w1, 3
    b.lo 1f
    ldr w1, [x20, 16]
    cmp w1, 1
    b.ne .Lrejected
    ldr x0, [x20]
    data_req 3
    b 1f
.Lrejected:
    mov x0, x22
    bl free
    mov x22, xzr
    mov w21, -6
1:  mov x0, x20
    bl aui_offer_drop
    mov x0, x19
    mov w1, 17
    mov x2, x22
    bl aui_packet_push
    ldr w1, [x19, DROP_POS]
    ldr w2, [x19, DROP_POS+4]
    stp w1, w2, [x0, 4]
    str w21, [x0, 12]
    ldr w1, [x19, DROP_FORMAT]
    str w1, [x0, 16]
    b .LdragDone
.Lorphan:
    mov x0, x22
    bl free
    b .LdragDone

internal aui_drag_dispose
    data_save
    ldr x0, [x19, DRAG_SRC]
    cbz x0, 1f
    bl aui_drag_cancel
1:  mov x0, x19
    bl aui_drag_leave
    ldr x0, [x19, DRAG_INFLIGHT]
    cbz x0, .LdragDone
    mov x0, x19
    mov w1, 17
    mov w2, -6
    mov x3, xzr
    bl aui_drag_received
    b .LdragDone
