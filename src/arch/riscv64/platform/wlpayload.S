#include "../abi.inc"
#include "../../../platform/wlstate.inc"
.text
/* Snapshot the destination slot before queue_event advances its tail. */
internal aui_packet_push
    addi sp, sp, -32
    sd s0, 0(sp)
    sd s1, 8(sp)
    sd ra, 16(sp)
    mv s1, a2
    li s0, PAYLOADS
    add s0, s0, a0
    lw t0, TAIL(a0)
    slli t0, t0, 3
    add s0, s0, t0
    call aui_queue_event
    lw t0, 0(a0)
    li t1, 10
    beq t0, t1, 1f
    sd s1, 0(s0)
    j 2f
1:  mv s0, a0
    mv a0, s1
    call free
    mv a0, s0
2:  ld s0, 0(sp)
    ld s1, 8(sp)
    ld ra, 16(sp)
    addi sp, sp, 32
    ret

internal aui_packets_clear
    addi sp, sp, -32
    sd s0, 0(sp)
    sd s1, 8(sp)
    sd ra, 16(sp)
    li s0, PAYLOADS
    add s0, s0, a0
    addi s1, s0, 1024
1:  ld a0, 0(s0)
    sd zero, 0(s0)
    beqz a0, 2f
    call free
2:  addi s0, s0, 8
    bne s0, s1, 1b
    ld s0, 0(sp)
    ld s1, 8(sp)
    ld ra, 16(sp)
    addi sp, sp, 32
    ret

function aui_window_payload
    li t0, 0
    beqz a0, 1f
    li t1, CURRENT_PACKET
    add a0, a0, t1
    ld a0, 0(a0)
    beqz a0, 1f
    lw t0, 0(a0)
    addi a0, a0, 8
1:  beqz a1, 2f
    sw t0, 0(a1)
2:  ret
endfunc aui_window_payload

/* Decode strict UTF-8 up to NUL. Return a signed 32-bit length or -1. */
.text
internal aui_utf8_length
    mv a1, a0
.Lbyte:
    lbu a2, 0(a1)
    beqz a2, .Lend
    addi a1, a1, 1
    li t0, 128
    bltu a2, t0, .Lbyte
    li t0, 194
    bltu a2, t0, .Lbad
    li t0, 244
    bgtu a2, t0, .Lbad
    lbu a3, 0(a1)
    li a4, 1
    li t0, 224
    bltu a2, t0, .Lcont
    li a4, 2
    bne a2, t0, 1f
    li t0, 160
    bltu a3, t0, .Lbad
1:  li t0, 237
    bne a2, t0, 2f
    li t0, 160
    bgeu a3, t0, .Lbad
2:  li t0, 240
    bltu a2, t0, .Lcont
    li a4, 3
    bne a2, t0, 3f
    li t0, 144
    bltu a3, t0, .Lbad
3:  li t0, 244
    bne a2, t0, .Lcont
    li t0, 144
    bgeu a3, t0, .Lbad
.Lcont:
    lbu a3, 0(a1)
    srli a3, a3, 6
    addi a3, a3, -2
    bnez a3, .Lbad
    addi a1, a1, 1
    addi a4, a4, -1
    bnez a4, .Lcont
    j .Lbyte
.Lend:
    sub a0, a1, a0
    srli a1, a0, 31
    bnez a1, .Lbad
    ret
.Lbad:
    li a0, -1
    ret
