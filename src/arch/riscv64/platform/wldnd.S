/* COPY only. The active transfer owns its offer until completion even
 * after another pointer enter. Split 4-byte-aligned event coordinates. */
#include "dataabi.inc"
function aui_drag_target
    beqz a0, .Lret
    li t0, 3
    bgtu a1, t0, .Linvalid
    li t0, 4096
    add t0, t0, a0
    sw a1, DRAG_ACCEPT-4096(t0)
    ld t1, DATA_DEVICE-4096(t0)
    snez a0, t1
.Lret:
    ret
.Linvalid:
    li a0, -1
    ret
endfunc aui_drag_target

function aui_drag_start
    beqz a0, .Lret
    beqz a3, .Lnone
    lw t0, SERIAL(a0)
    bne t0, a3, .Lnone
    li t0, 4096
    add t0, t0, a0
    ld t1, DATA_DEVICE-4096(t0)
    beqz t1, .Lnone
    beqz a2, .Linvalid
    addi t0, a1, -1
    li t1, 1
    bgtu t0, t1, .Linvalid
    data_save
    mv s2, a3
    mv s3, a1
    mv s4, a2
    ld a0, FIELD(DRAG_SRC)
    beqz a0, 1f
    lw t0, FIELD(DATA_VER)
    li t1, 3
    bgeu t0, t1, .Lbusy
    sd zero, FIELD(DRAG_SRC)
    call aui_source_drop
1:  mv a0, s0
    mv a1, s4
    li a2, 1
    beq s3, a2, 2f
    li a2, 4
2:  call aui_source_make
    bltz a0, .Lend
    sd a0, FIELD(DRAG_SRC)
    ld s5, 0(a0)
    lw t0, FIELD(DATA_VER)
    li t1, 3
    bltu t0, t1, 3f
    li t0, 1
    sw t0, 0(sp)
    mv a0, s5
    data_req 2
3:  ld t0, SURF(s0)
    sd s5, 0(sp)
    sd t0, 8(sp)
    sd zero, 16(sp)
    sw s2, 24(sp)
    ld a0, FIELD(DATA_DEVICE)
    data_req 0
    sw zero, SERIAL(s0)
    li a0, 1
    j .Lend
.Lbusy:
    li a0, -5
.Lend:
    data_done
.Lnone:
    li a0, 0
    ret
endfunc aui_drag_start

internal aui_drag_performed
internal aui_drag_action
    ret
internal aui_drag_cancel
    li a1, 19
    j .Lterminal
internal aui_drag_finished
    li a1, 18
.Lterminal:
    data_save
    ld a0, 8(s0)
    li t0, 4096
    add t0, a0, t0
    ld t1, DRAG_SRC-4096(t0)
    bne t1, s0, 1f
    sd zero, DRAG_SRC-4096(t0)
    call aui_queue_event
    lw t0, 20(s0)
    addi t0, t0, -4
    seqz t0, t0
    addi t0, t0, 1
    sw t0, 16(a0)
1:  mv a0, s0
    call aui_source_drop
    data_done

/* Signed wl_fixed * scale / (256 * 120). */
.Lxy:
    lw t0, SCALE(s0)
    mul a4, a4, t0
    mul a5, a5, t0
    li t0, 30720
    div a4, a4, t0
    div a5, a5, t0
    sw a4, FIELD(DRAG_POS)
    sw a5, FIELD(DRAG_POS+4)
    ret

internal aui_drag_enter
    data_save
    mv s2, a6
#ifdef AUI_PLATFORM_WLGROUP
    ld t0, SURF(s0)
    beq t0, a3, 9f
    sw zero, FIELD(DRAG_ACTIVE)
    ld a0, FIELD(DRAG_OFFER)
    sd zero, FIELD(DRAG_OFFER)
    call aui_offer_drop
    mv a0, s0
    mv a1, s2
    call aui_offer_take
    call aui_offer_drop
    j .LdragDone
9:
#endif
    sw a2, FIELD(DRAG_ENTER_SERIAL)
    jal ra, .Lxy
    ld a0, FIELD(DRAG_OFFER)
    call aui_offer_drop
    mv a0, s0
    mv a1, s2
    call aui_offer_take
    mv s2, a0
    sd a0, FIELD(DRAG_OFFER)
    sd zero, FIELD(DRAG_MASK)
    li t0, 1
    sw t0, FIELD(DRAG_ACTIVE)
    beqz a0, .Lreport
    lw t0, 8(s2)
    andi t1, t0, 3
    snez t1, t1
    andi t0, t0, 4
    srli t0, t0, 1
    or t0, t0, t1
    sw t0, FIELD(DRAG_MASK)
    lw t1, FIELD(DRAG_ACCEPT)
    and t0, t0, t1
    ld t1, FIELD(DRAG_INFLIGHT)
    beqz t1, 1f
    li t0, 0
1:  li t1, 3
    bne t0, t1, 2f
    li t0, 2
2:  sw t0, FIELD(DRAG_FORMAT)
    li s3, 0
    beqz t0, .Laccept
    lw t0, FIELD(DATA_VER)
    bltu t0, t1, 3f
    li t0, 1
    sw t0, 0(sp)
    sw t0, 8(sp)
    ld a0, 0(s2)
    data_req 4
3:  jal ra, .Lformat
    call aui_mime_name
    mv s3, a0
.Laccept:
    lw t0, FIELD(DRAG_ENTER_SERIAL)
    sw t0, 0(sp)
    sd s3, 8(sp)
    ld a0, 0(s2)
    data_req 0
.Lreport:
    li a1, 14
    jal ra, .Lhover
.LdragDone:
    data_done
.Lformat:
    li a0, 4
    lw t0, FIELD(DRAG_FORMAT)
    li t1, 2
    beq t0, t1, .Lret
    lw t0, 8(s2)
    andi t0, t0, 1
    sub a0, t1, t0
    ret

internal aui_drag_motion
    li t0, 4096
    add t0, a0, t0
    lw t0, DRAG_ACTIVE-4096(t0)
    beqz t0, .Lret
    data_save
    mv a5, a4
    mv a4, a3
    jal ra, .Lxy
    li a1, 15
    jal ra, .Lhover
    j .LdragDone
.Lhover:
    addi sp, sp, -16
    sd ra, 8(sp)
    mv a0, s0
    call aui_queue_event
    lw t0, FIELD(DRAG_POS)
    lw t1, FIELD(DRAG_POS+4)
    sw t0, 4(a0)
    sw t1, 8(a0)
    lw t0, FIELD(DRAG_MASK)
    lw t1, FIELD(DRAG_FORMAT)
    sw t0, 16(a0)
    sw t1, 12(a0)
    lw t0, FIELD(DRAG_ENTER_SERIAL)
    sw t0, 28(a0)
    ld ra, 8(sp)
    addi sp, sp, 16
    ret

internal aui_drag_leave
    li t0, 4096
    add t0, a0, t0
    lw t0, DRAG_ACTIVE-4096(t0)
    beqz t0, .Lret
    data_save
    sw zero, FIELD(DRAG_ACTIVE)
    li a1, 16
    jal ra, .Lhover
    ld a0, FIELD(DRAG_OFFER)
    sd zero, FIELD(DRAG_OFFER)
    call aui_offer_drop
    j .LdragDone

internal aui_drag_drop
    data_save
    sw zero, FIELD(DRAG_ACTIVE)
    ld s2, FIELD(DRAG_OFFER)
    sd zero, FIELD(DRAG_OFFER)
    beqz s2, .LdragDone
    lw t0, FIELD(DRAG_FORMAT)
    beqz t0, 3f
    sd s2, FIELD(DRAG_INFLIGHT)
    ld t1, FIELD(DRAG_POS)
    sd t1, FIELD(DROP_POS)
    sw t0, FIELD(DROP_FORMAT)
    li s3, -6
    lw t0, FIELD(DATA_VER)
    li t1, 3
    bltu t0, t1, 1f
    lw t0, 16(s2)
    li t1, 1
    bne t0, t1, 2f
1:  jal ra, .Lformat
    mv a2, a0
    mv a0, s0
    mv a1, s2
    li a3, 17
    call aui_offer_receive
    bgtz a0, .LdragDone
    mv s3, a0
2:  mv a0, s0
    li a1, 17
    mv a2, s3
    li a3, 0
    call aui_drag_received
    j .LdragDone
3:  mv a0, s2
    call aui_offer_drop
    j .LdragDone

internal aui_drag_received
    data_save
    mv s3, a2
    mv s4, a3
    ld s2, FIELD(DRAG_INFLIGHT)
    sd zero, FIELD(DRAG_INFLIGHT)
    beqz s2, .Lorphan
    li t0, 1
    bne s3, t0, 1f
    lw t0, FIELD(DATA_VER)
    li t1, 3
    bltu t0, t1, 1f
    lw t0, 16(s2)
    li t1, 1
    bne t0, t1, .Lrejected
    ld a0, 0(s2)
    data_req 3
    j 1f
.Lrejected:
    mv a0, s4
    call free
    li s4, 0
    li s3, -6
1:  mv a0, s2
    call aui_offer_drop
    mv a0, s0
    li a1, 17
    mv a2, s4
    call aui_packet_push
    lw t0, FIELD(DROP_POS)
    lw t1, FIELD(DROP_POS+4)
    sw t0, 4(a0)
    sw t1, 8(a0)
    sw s3, 12(a0)
    lw t0, FIELD(DROP_FORMAT)
    sw t0, 16(a0)
    j .LdragDone
.Lorphan:
    mv a0, s4
    call free
    j .LdragDone

internal aui_drag_dispose
    data_save
    ld a0, FIELD(DRAG_SRC)
    beqz a0, 1f
    call aui_drag_cancel
1:  mv a0, s0
    call aui_drag_leave
    ld t0, FIELD(DRAG_INFLIGHT)
    beqz t0, .LdragDone
    mv a0, s0
    li a1, 17
    li a2, -6
    li a3, 0
    call aui_drag_received
    j .LdragDone
