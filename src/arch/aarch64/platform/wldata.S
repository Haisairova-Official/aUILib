/* Offer = proxy, mime bits, actions, selection, padding, window.
 * Source = proxy, window, length, mime, immutable NUL-terminated bytes. */
#include "dataabi.inc"
#include "../../common/platform/data-listeners.inc"
internal aui_data_global
    ldr x4, [x0, DATA_MANAGER]
    cbnz x4, .Lnoop
    ldrb w4, [x2]
    cmp w4, 119
    b.ne .Lnoop
    data_save
    mov w20, w1
    mov w21, w3
    mov x0, x2
    data_got wl_data_device_manager_interface
    ldr x1, [x2]
    bl strcmp
    cbnz w0, 1f
    mov w3, 3
    cmp w21, w3
    csel w21, w21, w3, lo
    data_got wl_data_device_manager_interface
    ldr x1, [x2]
    stp x20, x1, [sp]
    stp x21, xzr, [sp, 16]
    ldr x0, [x19, REG]
    mov w3, w21
    data_req 0, 1
    str x0, [x19, DATA_MANAGER]
    str w20, [x19, DATA_ID]
    str w21, [x19, DATA_VER]
    mov x0, x19
    bl aui_data_attach
1:  data_done

internal aui_data_attach
    ldr x1, [x0, DATA_DEVICE]
    cbnz x1, .Lnoop
    ldr x1, [x0, DATA_MANAGER]
    cbz x1, .Lnoop
    ldr x2, [x0, SEAT]
    cbz x2, .Lnoop
    data_save
    stp xzr, x2, [sp]
    mov x0, x1
    data_got wl_data_device_interface
    ldr w3, [x19, DATA_VER]
    data_req 1, 1
    str x0, [x19, DATA_DEVICE]
    cbz x0, 1f
    data_listen .Ldevice
1:  data_done
.Lnoop:
    ret

internal aui_data_remove
    ldr w2, [x0, DATA_ID]
    cmp w1, w2
    b.eq aui_data_dispose
    ldr w2, [x0, SEAT_ID]
    cmp w1, w2
    b.ne .Lnoop
    mov w1, 0
    b .Ldispose
internal aui_data_dispose
    mov w1, 1
.Ldispose:
    data_save
    mov w20, w1
    bl aui_io_dispose
    ldr x0, [x19, DATA_PENDING]
    str xzr, [x19, DATA_PENDING]
    bl aui_offer_drop
#ifdef AUI_PLATFORM_WLCLIPBOARD
    mov x0, x19
    bl aui_clip_dispose
#endif
#ifdef AUI_PLATFORM_WLDND
    mov x0, x19
    bl aui_drag_dispose
#endif
    ldr x0, [x19, DATA_DEVICE]
    str xzr, [x19, DATA_DEVICE]
    cbz x0, 2f
    ldr w1, [x19, DATA_VER]
    cmp w1, 2
    b.lo 1f
    data_req 2, 0, 1
    b 2f
1:  bl wl_proxy_destroy
2:  cbz w20, 3f
    str wzr, [x19, DATA_ID]
    ldr x0, [x19, DATA_MANAGER]
    str xzr, [x19, DATA_MANAGER]
    cbz x0, 3f
    bl wl_proxy_destroy
3:  data_done

.Loffer:
    data_save
    mov x20, x2
    ldr x0, [x19, DATA_PENDING]
    bl aui_offer_drop
    mov w0, 1
    mov w1, 32
    bl calloc
    str x0, [x19, DATA_PENDING]
    cbz x0, 1f
    str x20, [x0]
    str x19, [x0, 24]
    mov x21, x0
    mov x0, x20
    data_listen .LofferListener,x21
    b 2f
1:  mov x0, x20
    data_req 2, 0, 1
2:  data_done

internal aui_offer_take
    mov x3, x0
    mov x0, xzr
    cbz x1, .Lnoop
    ldr x2, [x3, DATA_PENDING]
    cbz x2, .Lnoop
    ldr x4, [x2]
    cmp x4, x1
    b.ne .Lnoop
    str xzr, [x3, DATA_PENDING]
    mov x0, x2
    ret
#ifndef AUI_PLATFORM_WLDND
.LignoreEnter:
    mov x1, x6
    b .Lignore
#endif
#ifndef AUI_PLATFORM_WLCLIPBOARD
.LignoreSelection:
    mov x1, x2
#endif
#if !defined(AUI_PLATFORM_WLDND) || !defined(AUI_PLATFORM_WLCLIPBOARD)
.Lignore:
    str x30, [sp, -16]!
    bl aui_offer_take
    ldr x30, [sp], 16
#endif
internal aui_offer_drop
    cbz x0, .Lnoop
    data_save
    ldr x0, [x19]
    data_req 2, 0, 1
    mov x0, x19
    bl free
    data_done

internal aui_mime_name
    cmp w0, 1
    b.eq 1f
#ifdef AUI_PLATFORM_WLDND
    cmp w0, 4
    b.ne 2f
    data_addr x0, .Luri
    ret
2:
#endif
    data_addr x0, .Lplain
    ret
1:  data_addr x0, .Lutf
    ret
.Lmime:
    data_save
    mov x20, x2
    mov w21, 1
1:  mov w0, w21
    bl aui_mime_name
    mov x1, x0
    mov x0, x20
    bl strcmp
    cbz w0, 2f
    lsl w21, w21, 1
#ifdef AUI_PLATFORM_WLDND
    cmp w21, 4
#else
    cmp w21, 2
#endif
    b.ls 1b
    b 3f
2:  ldr w1, [x19, 8]
    orr w1, w1, w21
    str w1, [x19, 8]
3:  data_done
#ifdef AUI_PLATFORM_WLDND
.Lactions:
    str w2, [x0, 12]
    ret
.Laction:
    str w2, [x0, 16]
    ret
#endif

/* queue owns the read fd on all paths; close the write end after marshal */
internal aui_offer_receive
    data_save
    mov x20, x1
    mov w21, w2
    mov w22, w3
    add x0, sp, 40
    mov w1, 0x80000
    bl pipe2
    tbnz w0, 31, 2f
    mov x0, x19
    ldr w1, [sp, 40]
    mov w2, w22
    bl aui_io_read
    mov w23, w0
    tbnz w0, 31, 1f
    mov w0, w21
    bl aui_mime_name
    ldr w1, [sp, 44]
    stp x0, x1, [sp]
    ldr x0, [x20]
    data_req 1
    mov w23, 1
1:  ldr w0, [sp, 44]
    bl close
    mov w0, w23
    b 3f
2:  mov w0, -2
3:  data_done

/* Returns a source pointer or a signed, pointer-width error. */
internal aui_source_make
    data_save
    mov x20, x1
    mov w21, w2
    mov x0, x1
    bl aui_utf8_length
    tbnz w0, 31, .Linvalid
    cmp w0, 1048576
    b.hi .Llarge
    mov w22, w0
    add w0, w0, 25
    bl malloc
    cbz x0, .Lerror
    mov x23, x0
    str x19, [x23, 8]
    stp w22, w21, [x23, 16]
    add x0, x23, 24
    mov x1, x20
    add w2, w22, 1
    bl memcpy
    ldr x0, [x19, DATA_MANAGER]
    str xzr, [sp]
    data_got wl_data_source_interface
    ldr w3, [x19, DATA_VER]
    data_req 0, 1
    cbz x0, .LfailedSource
    str x0, [x23]
    data_listen .LsourceListener,x23
    mov w0, w21
    bl aui_mime_name
    str x0, [sp]
    ldr x0, [x23]
    data_req 0
    cmp w21, 1
    b.ne 1f
    data_addr x0, .Lplain
    str x0, [sp]
    ldr x0, [x23]
    data_req 0
1:  mov x0, x23
    b 2f
.LfailedSource:
    mov x0, x23
    bl free
.Lerror:
    mov x0, -2
    b 2f
.Linvalid:
    mov x0, -1
    b 2f
.Llarge:
    mov x0, -3
2:  data_done

.Lsend:
    data_save
    mov x20, x2
    mov w21, w3
    ldr w0, [x19, 20]
    bl aui_mime_name
    mov x1, x0
    mov x0, x20
    bl strcmp
    cbz w0, 1f
    ldr w1, [x19, 20]
    cmp w1, 1
    b.ne 2f
    mov x0, x20
    data_addr x1, .Lplain
    bl strcmp
    cbnz w0, 2f
1:  ldr x0, [x19, 8]
    mov w1, w21
    add x2, x19, 24
    ldr w3, [x19, 16]
    bl aui_io_send
    tbz w0, 31, 3f
    mov w1, w0
    ldr x0, [x19, 8]
    bl aui_data_sent
    b 3f
2:  mov w0, w21
    bl close
3:  data_done
.Lcancel:
#ifdef AUI_PLATFORM_WLCLIPBOARD
    ldr x1, [x0, 8]
    ldr x2, [x1, CLIP_SOURCE]
    cmp x2, x0
    b.ne 1f
    str xzr, [x1, CLIP_SOURCE]
    b aui_source_drop
1:
#endif
#ifdef AUI_PLATFORM_WLDND
    b aui_drag_cancel
#endif
internal aui_source_drop
    cbz x0, .Lnoop
    data_save
    ldr x0, [x19]
    data_req 1, 0, 1
    mov x0, x19
    bl free
    data_done

internal aui_data_sent
    stp x1, x30, [sp, -16]!
    mov w1, 20
    bl aui_queue_event
    ldp x1, x30, [sp], 16
    str w1, [x0, 12]
    ret
internal aui_data_received
#ifdef AUI_PLATFORM_WLCLIPBOARD
    cmp w1, 13
    b.ne 1f
    str wzr, [x0, CLIP_READING]
    stp x2, x30, [sp, -16]!
    mov x2, x3
    bl aui_packet_push
    ldp x2, x30, [sp], 16
    str w2, [x0, 12]
    ret
1:
#endif
#ifdef AUI_PLATFORM_WLDND
    b aui_drag_received
#else
    mov x0, x3
    b free
#endif
#include "wltransfer.inc"
