/* RV64GC. A pending offer transfers to one consumer, independently of the
 * source whose bytes remain live until replacement or cancellation. */
#include "dataabi.inc"
#include "../../common/platform/data-listeners.inc"
internal aui_data_global
    li t0, 4096
    add t0, a0, t0
    ld t1, DATA_MANAGER-4096(t0)
    bnez t1, .Lnoop
    lbu t1, 0(a2)
    li t2, 119
    bne t1, t2, .Lnoop
    data_save
    mv s2, a1
    mv s3, a3
    mv a0, a2
    data_got wl_data_device_manager_interface
    ld a1, 0(a2)
    call strcmp
    bnez a0, 2f
    li t0, 3
    bleu s3, t0, 1f
    mv s3, t0
1:  data_got wl_data_device_manager_interface
    ld t0, 0(a2)
    sw s2, 0(sp)
    sd t0, 8(sp)
    sw s3, 16(sp)
    sd zero, 24(sp)
    ld a0, REG(s0)
    mv a3, s3
    data_req 0, 1
    sd a0, FIELD(DATA_MANAGER)
    sw s2, FIELD(DATA_ID)
    sw s3, FIELD(DATA_VER)
    mv a0, s0
    call aui_data_attach
2:  data_done

internal aui_data_attach
    li t0, 4096
    add t0, a0, t0
    ld t1, DATA_DEVICE-4096(t0)
    bnez t1, .Lnoop
    ld t1, DATA_MANAGER-4096(t0)
    beqz t1, .Lnoop
    ld a2, SEAT(a0)
    beqz a2, .Lnoop
    data_save
    sd zero, 0(sp)
    sd a2, 8(sp)
    mv a0, t1
    data_got wl_data_device_interface
    lw a3, FIELD(DATA_VER)
    data_req 1, 1
    sd a0, FIELD(DATA_DEVICE)
    beqz a0, 1f
    data_listen .Ldevice
1:  data_done
.Lnoop:
    ret

internal aui_data_remove
    li t0, 4096
    add t0, a0, t0
    lw t0, DATA_ID-4096(t0)
    beq a1, t0, aui_data_dispose
    lw t0, SEAT_ID(a0)
    bne a1, t0, .Lnoop
    li a1, 0
    j .Ldispose
internal aui_data_dispose
    li a1, 1
.Ldispose:
    data_save
    mv s2, a1
    call aui_io_dispose
    ld a0, FIELD(DATA_PENDING)
    sd zero, FIELD(DATA_PENDING)
    call aui_offer_drop
#ifdef AUI_PLATFORM_WLCLIPBOARD
    mv a0, s0
    call aui_clip_dispose
#endif
#ifdef AUI_PLATFORM_WLDND
    mv a0, s0
    call aui_drag_dispose
#endif
    ld a0, FIELD(DATA_DEVICE)
    sd zero, FIELD(DATA_DEVICE)
    beqz a0, 2f
    lw t0, FIELD(DATA_VER)
    li t1, 2
    bltu t0, t1, 1f
    data_req 2, 0, 1
    j 2f
1:  call wl_proxy_destroy
2:  beqz s2, 3f
    sw zero, FIELD(DATA_ID)
    ld a0, FIELD(DATA_MANAGER)
    sd zero, FIELD(DATA_MANAGER)
    beqz a0, 3f
    call wl_proxy_destroy
3:  data_done

.Loffer:
    data_save
    mv s2, a2
    ld a0, FIELD(DATA_PENDING)
    call aui_offer_drop
    li a0, 1
    li a1, 32
    call calloc
    sd a0, FIELD(DATA_PENDING)
    beqz a0, 1f
    sd s2, 0(a0)
    sd s0, 24(a0)
    mv s3, a0
    mv a0, s2
    data_listen .LofferListener,s3
    j 2f
1:  mv a0, s2
    data_req 2, 0, 1
2:  data_done

internal aui_offer_take
    li t0, 4096
    add t0, t0, a0
    li a0, 0
    beqz a1, .Lnoop
    ld t1, DATA_PENDING-4096(t0)
    beqz t1, .Lnoop
    ld t2, 0(t1)
    bne t2, a1, .Lnoop
    sd zero, DATA_PENDING-4096(t0)
    mv a0, t1
    ret
#ifndef AUI_PLATFORM_WLDND
.LignoreEnter:
    mv a1, a6
    j .Lignore
#endif
#ifndef AUI_PLATFORM_WLCLIPBOARD
.LignoreSelection:
    mv a1, a2
#endif
#if !defined(AUI_PLATFORM_WLDND) || !defined(AUI_PLATFORM_WLCLIPBOARD)
.Lignore:
    addi sp, sp, -16
    sd ra, 8(sp)
    call aui_offer_take
    ld ra, 8(sp)
    addi sp, sp, 16
#endif
internal aui_offer_drop
    beqz a0, .Lnoop
    data_save
    ld a0, 0(s0)
    data_req 2, 0, 1
    mv a0, s0
    call free
    data_done

internal aui_mime_name
    li t0, 1
    beq a0, t0, 1f
#ifdef AUI_PLATFORM_WLDND
    li t0, 4
    bne a0, t0, 2f
    lla a0, .Luri
    ret
2:
#endif
    lla a0, .Lplain
    ret
1:  lla a0, .Lutf
    ret
.Lmime:
    data_save
    mv s2, a2
    li s3, 1
1:  mv a0, s3
    call aui_mime_name
    mv a1, a0
    mv a0, s2
    call strcmp
    beqz a0, 2f
    slli s3, s3, 1
#ifdef AUI_PLATFORM_WLDND
    li t0, 4
#else
    li t0, 2
#endif
    bleu s3, t0, 1b
    j 3f
2:  lw t0, 8(s0)
    or t0, t0, s3
    sw t0, 8(s0)
3:  data_done
#ifdef AUI_PLATFORM_WLDND
.Lactions:
    sw a2, 12(a0)
    ret
.Laction:
    sw a2, 16(a0)
    ret
#endif

/* The IO queue consumes the read end even on a failure. */
internal aui_offer_receive
    data_save
    mv s2, a1
    mv s3, a2
    mv s4, a3
    addi a0, sp, 40
    li a1, 0x80000
    call pipe2
    bltz a0, 2f
    mv a0, s0
    lw a1, 40(sp)
    mv a2, s4
    call aui_io_read
    mv s5, a0
    bltz a0, 1f
    mv a0, s3
    call aui_mime_name
    lw t0, 44(sp)
    sd a0, 0(sp)
    sw t0, 8(sp)
    ld a0, 0(s2)
    data_req 1
    li s5, 1
1:  lw a0, 44(sp)
    call close
    mv a0, s5
    j 3f
2:  li a0, -2
3:  data_done

internal aui_source_make
    data_save
    mv s2, a1
    mv s3, a2
    mv a0, a1
    call aui_utf8_length
    bltz a0, .Linvalid
    li t0, 1048576
    bgtu a0, t0, .Llarge
    mv s4, a0
    addi a0, a0, 25
    call malloc
    beqz a0, .Lerror
    mv s5, a0
    sd s0, 8(s5)
    sw s4, 16(s5)
    sw s3, 20(s5)
    addi a0, s5, 24
    mv a1, s2
    addi a2, s4, 1
    call memcpy
    ld a0, FIELD(DATA_MANAGER)
    sd zero, 0(sp)
    data_got wl_data_source_interface
    lw a3, FIELD(DATA_VER)
    data_req 0, 1
    beqz a0, .LfailedSource
    sd a0, 0(s5)
    data_listen .LsourceListener,s5
    mv a0, s3
    call aui_mime_name
    sd a0, 0(sp)
    ld a0, 0(s5)
    data_req 0
    li t0, 1
    bne s3, t0, 1f
    lla t0, .Lplain
    sd t0, 0(sp)
    ld a0, 0(s5)
    data_req 0
1:  mv a0, s5
    j 2f
.LfailedSource:
    mv a0, s5
    call free
.Lerror:
    li a0, -2
    j 2f
.Linvalid:
    li a0, -1
    j 2f
.Llarge:
    li a0, -3
2:  data_done

.Lsend:
    data_save
    mv s2, a2
    mv s3, a3
    lw a0, 20(s0)
    call aui_mime_name
    mv a1, a0
    mv a0, s2
    call strcmp
    beqz a0, 1f
    lw t0, 20(s0)
    li t1, 1
    bne t0, t1, 2f
    mv a0, s2
    lla a1, .Lplain
    call strcmp
    bnez a0, 2f
1:  ld a0, 8(s0)
    mv a1, s3
    addi a2, s0, 24
    lw a3, 16(s0)
    call aui_io_send
    bgez a0, 3f
    mv a1, a0
    ld a0, 8(s0)
    call aui_data_sent
    j 3f
2:  mv a0, s3
    call close
3:  data_done
.Lcancel:
#ifdef AUI_PLATFORM_WLCLIPBOARD
    ld t0, 8(a0)
    li t1, 4096
    add t0, t0, t1
    ld t1, CLIP_SOURCE-4096(t0)
    bne t1, a0, 1f
    sd zero, CLIP_SOURCE-4096(t0)
    tail aui_source_drop
1:
#endif
#ifdef AUI_PLATFORM_WLDND
    tail aui_drag_cancel
#endif
internal aui_source_drop
    beqz a0, .Lnoop
    data_save
    ld a0, 0(s0)
    data_req 1, 0, 1
    mv a0, s0
    call free
    data_done

internal aui_data_sent
    addi sp, sp, -16
    sd ra, 8(sp)
    sw a1, 0(sp)
    li a1, 20
    call aui_queue_event
    lw t0, 0(sp)
    sw t0, 12(a0)
    ld ra, 8(sp)
    addi sp, sp, 16
    ret
internal aui_data_received
#ifdef AUI_PLATFORM_WLCLIPBOARD
    li t0, 13
    bne a1, t0, 1f
    li t0, 4096
    add t0, t0, a0
    sw zero, CLIP_READING-4096(t0)
    addi sp, sp, -16
    sd ra, 8(sp)
    sw a2, 0(sp)
    mv a2, a3
    call aui_packet_push
    lw t0, 0(sp)
    sw t0, 12(a0)
    ld ra, 8(sp)
    addi sp, sp, 16
    ret
1:
#endif
#ifdef AUI_PLATFORM_WLDND
    tail aui_drag_received
#else
    mv a0, a3
    tail free
#endif
#include "wltransfer.inc"
