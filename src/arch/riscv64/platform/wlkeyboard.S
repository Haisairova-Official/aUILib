#include "../abi.inc"
#include "../../../platform/wlstate.inc"
.section .data.rel.ro,"aw"
.balign 8
.hidden aui_key_listener
.globl aui_key_listener
aui_key_listener: .quad .Lmap,.Lnoop,.Lblur,.Lkey,.Lmods
#ifdef AUI_PLATFORM_WLREPEAT
    .quad aui_repeat_info
#endif
.text
.Lnoop:
#ifdef AUI_PLATFORM_WLGROUP
    ld t0, SURF(a0)
    xor t0, t0, a3
    seqz t0, t0
    li t1, WG_KEY
    add t1, t1, a0
    sb t0, 0(t1)
#ifdef AUI_PLATFORM_WLCLIPBOARD
    beqz t0, .Lignore
    tail aui_clip_focus
#endif
#endif
.Lignore:
    ret
.Lblur:
#ifdef AUI_PLATFORM_WLGROUP
    ld t0, SURF(a0)
    bne t0, a3, .Lignore
    li t1, WG_KEY
    add t1, t1, a0
    sb zero, 0(t1)
#endif
#ifdef AUI_PLATFORM_WLREPEAT
    li t0, WAIT_BASE
    add t0, t0, a0
    sd zero, 0(t0)
#endif
#ifdef AUI_PLATFORM_WLCLIPBOARD
    addi sp, sp, -16
    sd a0, 0(sp)
    sd ra, 8(sp)
    call aui_clip_blur
    ld a0, 0(sp)
    ld ra, 8(sp)
    addi sp, sp, 16
#endif
    sw zero, MODS(a0)
    li a1, 7
    tail aui_queue_event

/* keymap(data, keyboard, format, fd, size). The mmap size is size_t,
 * so explicitly zero-extend the incoming unsigned 32-bit byte count. */
.Lmap:
    addi sp, sp, -64
    sd s0, 0(sp)
    sd s1, 8(sp)
    sd s2, 16(sp)
    sd s3, 24(sp)
    sd s4, 32(sp)
    sd s5, 40(sp)
    sd ra, 48(sp)
    mv s0, a0
    mv s1, a3
    slli s2, a4, 32
    srli s2, s2, 32
    mv s3, a2
#ifdef AUI_PLATFORM_WLREPEAT
    li t0, WAIT_BASE
    add t0, t0, s0
    sd zero, 0(t0)
#endif
    sw zero, MODS(s0)
    ld a0, XKB(s0)
    sd zero, XKB(s0)
    call xkb_state_unref
    li t0, 1
    bne s3, t0, .Lclose
    li t0, 2
    bltu s2, t0, .Lclose
    li a0, 0
    mv a1, s2
    li a2, 1
    li a3, 2
    mv a4, s1
    li a5, 0
    call mmap
    li t0, -1
    beq a0, t0, .Lclose
    mv s3, a0
    li a0, 0
    call xkb_context_new
    beqz a0, .Lunmap
    mv s4, a0
    mv a1, s3
    addi a2, s2, -1
    li a3, 1
    li a4, 0
    call xkb_keymap_new_from_buffer
    mv s5, a0
    mv a0, s4
    call xkb_context_unref
    beqz s5, .Lunmap
    mv a0, s5
    call xkb_state_new
    sd a0, XKB(s0)
    mv a0, s5
    call xkb_keymap_unref
.Lunmap:
    mv a0, s3
    mv a1, s2
    call munmap
.Lclose:
    mv a0, s1
    ld s0, 0(sp)
    ld s1, 8(sp)
    ld s2, 16(sp)
    ld s3, 24(sp)
    ld s4, 32(sp)
    ld s5, 40(sp)
    ld ra, 48(sp)
    addi sp, sp, 64
    tail close
.Lmods:
#ifdef AUI_PLATFORM_WLGROUP
    li t0, WG_KEY
    add t0, t0, a0
    lbu t0, 0(t0)
    beqz t0, .Lignore
#endif
    or t0, a3, a4
    or t0, t0, a5
    sw t0, MODS(a0)
    ld a0, XKB(a0)
    beqz a0, .Lignore
    mv a1, a3
    mv a2, a4
    mv a3, a5
    li a4, 0
    li a5, 0
    tail xkb_state_update_mask

.Lkey:
#ifdef AUI_PLATFORM_WLGROUP
    li t0, WG_KEY
    add t0, t0, a0
    lbu t0, 0(t0)
    beqz t0, .Lignore
#endif
    addi sp, sp, -48
    sd s0, 0(sp)
    sd s1, 8(sp)
    sd s2, 16(sp)
    sd s3, 24(sp)
    sd s4, 32(sp)
    sd ra, 40(sp)
    mv s0, a0
    mv s1, a2
    addiw s2, a4, 8
    mv s3, a5
#ifdef AUI_PLATFORM_WLCLIPBOARD
    li t0, 1
    bne s3, t0, 1f
    li t0, CLIP_SERIAL
    add t0, t0, s0
    sw s1, 0(t0)
1:
#endif
    li a1, 6
    call aui_queue_event
    lw t0, 0(a0)
    li t1, 6
    bne t0, t1, .Lreturn
    mv s4, a0
    sw s1, 28(s4)
    sw s3, 12(s4)
    ld a0, XKB(s0)
    beqz a0, .Lreturn
    mv a1, s2
    call xkb_state_key_get_one_sym
    sw a0, 16(s4)
    ld a0, XKB(s0)
    mv a1, s2
    call xkb_state_key_get_utf32
    sw a0, 24(s4)
#ifdef AUI_PLATFORM_WLREPEAT
    mv a0, s0
    mv a1, s2
    mv a2, s3
    call aui_repeat_key
#endif
.Lreturn:
    ld s0, 0(sp)
    ld s1, 8(sp)
    ld s2, 16(sp)
    ld s3, 24(sp)
    ld s4, 32(sp)
    ld ra, 40(sp)
    addi sp, sp, 48
    ret
