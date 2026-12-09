#include "../abi.inc"
#include "../../../platform/wlstate.inc"
/* Address all timer and repeat fields from the first wait slot. */
.equ RATE,R_RATE-WAIT_BASE
.equ DELAY,R_DELAY-WAIT_BASE
.equ REMAIN,R_REMAINDER-WAIT_BASE
.equ START,R_START-WAIT_BASE
.equ TICKED,R_TICKED-WAIT_BASE
.equ COMPOSING,R_COMPOSING-WAIT_BASE
.text
internal aui_repeat_info
    li t0, WAIT_BASE
    add a0, a0, t0
    blez a2, .Ldisable
    bltz a3, .Ldisable
    li t0, 1000
    bleu a2, t0, 1f
    mv a2, t0
1:  sw a2, RATE(a0)
    sw a3, DELAY(a0)
    ld t0, 0(a0)
    beqz t0, .Lret
    sw zero, REMAIN(a0)
    lw t0, TICKED(a0)
    beqz t0, .Lfirst
    addi sp, sp, -16
    sd a0, 0(sp)
    sd ra, 8(sp)
    call aui_now_ms
    mv a1, a0
    ld a0, 0(sp)
    ld ra, 8(sp)
    addi sp, sp, 16
    sd a1, 16(a0)
    j .Ladvance
.Ldisable:
    sw zero, RATE(a0)
.Lstop:
    sd zero, 0(a0)
.Lret:
    ret

internal aui_repeat_key
    ld t1, XKB(a0)
    li t0, WAIT_BASE
    add a0, a0, t0
    li t0, 1
    beq a2, t0, .Lpress
    lw t0, 8(a0)
    beq a1, t0, .Lstop
    ret
.Lpress:
    lw t0, RATE(a0)
    beqz t0, .Lret
#ifdef AUI_PLATFORM_WLIME
    lw t0, COMPOSING(a0)
    bnez t0, .Lret
#endif
    beqz t1, .Lret
    addi sp, sp, -32
    sd s0, 0(sp)
    sd s1, 8(sp)
    sd ra, 16(sp)
    mv s0, a0
    mv s1, a1
    mv a0, t1
    call xkb_state_get_keymap
    mv a1, s1
    call xkb_keymap_key_repeats
    beqz a0, 1f
    call aui_now_ms
    sd a0, START(s0)
    sw zero, TICKED(s0)
    sw zero, REMAIN(s0)
    sd s1, 8(s0)
    li t0, -1
    sd t0, 24(s0)
    lla t0, .Ltick
    sd t0, 0(s0)
    mv a0, s0
    jal .Lfirst
1:  ld s0, 0(sp)
    ld s1, 8(sp)
    ld ra, 16(sp)
    addi sp, sp, 32
    ret
.Lfirst:
    lw t0, DELAY(a0)
    ld t1, START(a0)
    add t0, t0, t1
    bnez t0, 1f
    li t0, 1
1:  sd t0, 16(a0)
    ret

/* A late wakeup can yield a single repeat. Never borrow a real serial. */
.Ltick:
    addi sp, sp, -48
    sd s0, 0(sp)
    sd s1, 8(sp)
    sd s2, 16(sp)
    sd s3, 24(sp)
    sd ra, 32(sp)
    mv s0, a0
    mv s1, a1
    li s2, WAIT_BASE
    add s2, s2, s0
    ld t0, XKB(a0)
    beqz t0, .Lcancel
    li a1, 6
    call aui_queue_event
    lw t0, 0(a0)
    li t1, 6
    bne t0, t1, .Lcancel
    mv s3, a0
    li t0, 2
    sw t0, 12(s3)
    sw zero, 28(s3)
    ld a0, XKB(s0)
    mv a1, s1
    call xkb_state_key_get_one_sym
    sw a0, 16(s3)
    ld a0, XKB(s0)
    mv a1, s1
    call xkb_state_key_get_utf32
    sw a0, 24(s3)
    li t0, 1
    sw t0, TICKED(s2)
    mv a0, s2
    jal .Ladvance
    call aui_now_ms
    ld t0, 16(s2)
    bgtu t0, a0, .Ldone
    sd a0, 16(s2)
    sw zero, REMAIN(s2)
    mv a0, s2
    jal .Ladvance
    j .Ldone
.Lcancel:
    sd zero, 0(s2)
.Ldone:
    ld s0, 0(sp)
    ld s1, 8(sp)
    ld s2, 16(sp)
    ld s3, 24(sp)
    ld ra, 32(sp)
    addi sp, sp, 48
    ret
.Ladvance:
    lw t0, REMAIN(a0)
    lw t1, RATE(a0)
    addi t0, t0, 1000
    divu t2, t0, t1
    remu t0, t0, t1
    sw t0, REMAIN(a0)
    ld t1, 16(a0)
    add t1, t1, t2
    sd t1, 16(a0)
    ret
