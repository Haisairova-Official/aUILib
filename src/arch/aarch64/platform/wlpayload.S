#include "../abi.inc"
#include "../../../platform/wlstate.inc"
.text
/* Consumes the allocation in x2, even when queue overflow produces RESET. */
internal aui_packet_push
    stp x19, x30, [sp, -32]!
    str x20, [sp, 16]
    mov x20, x2
    mov x19, PAYLOADS
    add x19, x0, x19
    ldr w3, [x0, TAIL]
    add x19, x19, x3, lsl 3
    bl aui_queue_event
    ldr w1, [x0]
    cmp w1, 10
    b.eq 1f
    str x20, [x19]
    b 2f
1:  mov x19, x0
    mov x0, x20
    bl free
    mov x0, x19
2:  ldr x20, [sp, 16]
    ldp x19, x30, [sp], 32
    ret

internal aui_packets_clear
    stp x19, x30, [sp, -32]!
    str x20, [sp, 16]
    mov x19, PAYLOADS
    add x19, x0, x19
    add x20, x19, 1024
1:  ldr x0, [x19]
    str xzr, [x19], 8
    cbz x0, 2f
    bl free
2:  cmp x19, x20
    b.ne 1b
    ldr x20, [sp, 16]
    ldp x19, x30, [sp], 32
    ret

function aui_window_payload
    mov w2, 0
    cbz x0, 1f
    ldr x0, [x0, CURRENT_PACKET]
    cbz x0, 1f
    ldr w2, [x0], 8
1:  cbz x1, 2f
    str w2, [x1]
2:  ret
endfunc aui_window_payload

/* Decode strict UTF-8 up to NUL. Return a signed 32-bit length or -1. */
.text
internal aui_utf8_length
    mov x1, x0
.Lbyte:
    ldrb w2, [x1], 1
    cbz w2, .Lend
    cmp w2, 128
    b.lo .Lbyte
    cmp w2, 194
    b.lo .Lbad
    cmp w2, 244
    b.hi .Lbad
    ldrb w3, [x1]
    mov w4, 1
    cmp w2, 224
    b.lo .Lcont
    mov w4, 2
    b.ne 1f
    cmp w3, 160
    b.lo .Lbad
1:  cmp w2, 237
    b.ne 2f
    cmp w3, 160
    b.hs .Lbad
2:  cmp w2, 240
    b.lo .Lcont
    mov w4, 3
    b.ne 3f
    cmp w3, 144
    b.lo .Lbad
3:  cmp w2, 244
    b.ne .Lcont
    cmp w3, 144
    b.hs .Lbad
.Lcont:
    ldrb w3, [x1], 1
    sub w3, w3, 128
    cmp w3, 63
    b.hi .Lbad
    subs w4, w4, 1
    b.ne .Lcont
    b .Lbyte
.Lend:
    sub x0, x1, x0
    sub x0, x0, 1
    lsr x1, x0, 31
    cbnz x1, .Lbad
    ret
.Lbad:
    mov w0, -1
    ret
