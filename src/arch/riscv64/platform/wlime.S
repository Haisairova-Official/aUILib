/* Wayland text-input-v3. Use the LP64D ABI for protocol and libc calls.
 * s0=window, s1=window+IME. Keep 40 bytes for a state or wire arguments. */
#include "../abi.inc"
#include "../../../platform/wlstate.inc"
#include "../../../platform/wlime.inc"
#include "../../common/platform/imefields.inc"

.macro ime_base dst
    li \dst, IME
    add \dst, \dst, a0
.endm
.macro save_ime
    addi sp, sp, -112
    sd s0, 48(sp)
    sd s1, 56(sp)
    sd s2, 64(sp)
    sd s3, 72(sp)
    sd s4, 80(sp)
    sd s5, 88(sp)
    sd s6, 96(sp)
    sd ra, 104(sp)
    mv s0, a0
    ime_base s1
.endm
.macro restore_ime
    ld s0, 48(sp)
    ld s1, 56(sp)
    ld s2, 64(sp)
    ld s3, 72(sp)
    ld s4, 80(sp)
    ld s5, 88(sp)
    ld s6, 96(sp)
    ld ra, 104(sp)
    addi sp, sp, 112
    ret
.endm
.macro req op,new=0,drop=0
    li a1, \op
.if !\new
    li a2, 0
.endif
    li a3, 1
    li a4, \drop
    mv a5, sp
    call wl_proxy_marshal_array_flags
.endm
.macro input_req op
    ld a0, INPUT(s1)
    req \op
.endm
.macro take field
    ld a0, \field(s1)
    sd zero, \field(s1)
.endm

internal aui_ime_global
    ime_base t0
    ld t1, MANAGER(t0)
    bnez t1, .Lret
    lbu t1, 0(a2)
    li t2, 'z'
    bne t1, t2, .Lret
    save_ime
    mv s2, a1
    mv a0, a2
    lla s3, .Lzwp_text_input_manager_v3
    ld a1, 0(s3)
    call strcmp
    bnez a0, 1f
    ld a0, REG(s0)
    mv a2, s3
    ld t0, 0(a2)
    sd s2, 0(sp)
    sd t0, 8(sp)
    li t1, 1
    sd t1, 16(sp)
    sd zero, 24(sp)
    req 0,1
    sd a0, MANAGER(s1)
    sw s2, MANAGER_ID(s1)
    mv a0, s0
    call aui_ime_attach
1:  restore_ime
.Lret:
    ret

internal aui_ime_attach
    ime_base t0
    ld a1, MANAGER(t0)
    beqz a1, .Lret
    ld a2, INPUT(t0)
    bnez a2, .Lret
    ld a3, SEAT(a0)
    beqz a3, .Lret
    save_ime
    sd zero, 0(sp)
    sd a3, 8(sp)
    mv a0, a1
    lla a2, .Lzwp_text_input_v3
    req 1,1
    sd a0, INPUT(s1)
    beqz a0, 1f
    lla a1, .Llistener
    mv a2, s0
    call wl_proxy_add_listener
1:  restore_ime

.Ldiscard:
    save_ime
    sw zero, INVALID_BATCH(s1)
    take COMMIT
    call free
    take PREEDIT
    call free
    sd zero, CUR_BEGIN(s1)
    sd zero, DELETE(s1)
    restore_ime

internal aui_ime_remove
    ime_base t0
    lw a2, MANAGER_ID(t0)
    beq a1, a2, 1f
    lw a2, SEAT_ID(a0)
    bne a1, a2, .Lret
    li a1, 0
    j .Ldrop
1:  li a1, 1
    j .Ldrop
internal aui_ime_dispose
    li a1, 2
.Ldrop:
    save_ime
    mv s2, a1
    li t0, 2
    beq s2, t0, 1f
    jal .Lleave
    j 2f
1:  jal .Ldiscard
2:  sw zero, FIELD(s1)
    take STATE
    call free
    take INPUT
    beqz a0, 3f
    req 0,0,1
3:  sw zero, COUNT(s1)
    sw zero, MIN_SERIAL(s1)
    beqz s2, 4f
    sw zero, MANAGER_ID(s1)
    take MANAGER
    beqz a0, 4f
    req 0,0,1
4:  restore_ime

.Lenter:
    ld a3, SURF(a0)
    bne a2, a3, .Lret
    ime_base t0
    li a1, 1
    sw a1, ENTERED(t0)
    tail aui_ime_rescale
.LsurfaceLeave:
#ifdef AUI_PLATFORM_WLGROUP
    ld a3, SURF(a0)
    bne a2, a3, .Lret
#endif
.Lleave:
    ime_base t0
    sw zero, ENTERED(t0)
    li a1, 0
.Ldisable:
    save_ime
    mv s2, a1
    sd zero, HOLD(s1)
    jal .Ldiscard
    lw a1, ENABLED(s1)
    beqz a1, 1f
    sw zero, ENABLED(s1)
    mv a0, s0
    lw a1, COUNT(s1)
    jal .Lpublish
    beqz s2, 2f
    input_req 2
    input_req 7
    lw a1, COUNT(s1)
    addiw a1, a1, 1
    sw a1, COUNT(s1)
2:  lw a1, COUNT(s1)
    addiw a1, a1, 1
    sw a1, MIN_SERIAL(s1)
1:  restore_ime

function aui_ime_focus
    save_ime
    beqz s0, .Lbad
    ld a2, INPUT(s1)
    beqz a2, .Lmissing
    beqz a1, .Loff
    mv s2, a1
    lw a2, 32(s2)
    blez a2, .Lbad
    lw a3, 36(s2)
    sltiu a3, a3, 4
    beqz a3, .Lbad
    lw a2, 24(s2)
    lw a3, 28(s2)
    or a2, a2, a3
    bltz a2, .Lbad
    ld s3, 0(s2)
    beqz s3, .Lbad
    mv a0, s3
    call aui_utf8_length
    bltz a0, .Lbad
    mv s4, a0
    lw s5, 8(s2)
    lw s6, 12(s2)
    bgtu s5, s4, .Lbad
    bgtu s6, s4, .Lbad
    add a1, s3, s5
    lbu a1, 0(a1)
    srli a1, a1, 6
    li a2, 2
    beq a1, a2, .Lbad
    add a1, s3, s6
    lbu a1, 0(a1)
    srli a1, a1, 6
    beq a1, a2, .Lbad
    sd zero, 0(sp)
    sw s5, 8(sp)
    sw s6, 12(sp)
    ld a1, 16(s2)
    ld a2, 24(s2)
    ld a3, 32(s2)
    sd a1, 16(sp)
    sd a2, 24(sp)
    sd a3, 32(sp)
    lw a4, 36(s2)
    andi a4, a4, 1
    bnez a4, .Lsave

    /* Include both endpoints in a 4000-byte surrounding text window.
     * Never retain surrounding text from a password field. */
    mv a1, s5
    mv a2, s6
    bleu a1, a2, 1f
    mv a1, s6
    mv a2, s5
1:  sub a3, a2, a1
    li a4, 4000
    bgtu a3, a4, .Lsave
    sub a3, a4, a3
    srli a3, a3, 1
    sub a1, a1, a3
    bgez a1, 2f
    li a1, 0
2:  add a2, a1, a4
    bleu a2, s4, 3f
    mv a2, s4
    sub a1, a2, a4
    bgez a1, 3f
    li a1, 0
3:  add t0, s3, a1
    lbu t0, 0(t0)
    srli t0, t0, 6
    li t1, 2
    bne t0, t1, 4f
    addi a1, a1, 1
    j 3b
4:  add t0, s3, a2
    lbu t0, 0(t0)
    srli t0, t0, 6
    bne t0, t1, 5f
    addi a2, a2, -1
    j 4b
5:  sub s5, s5, a1
    sub s6, s6, a1
    sw s5, 8(sp)
    sw s6, 12(sp)
    add a0, s3, a1
    sub a1, a2, a1
    call strndup
    beqz a0, .Lbad
    sd a0, 0(sp)
.Lsave:
    lw t0, 32(sp)
    lw t1, FIELD(s1)
    bne t0, t1, .Lswitch
    lw t0, 36(sp)
    lw t1, FLAGS(s1)
    xor t0, t0, t1
    andi t0, t0, 1
    bnez t0, .Lswitch
    ld t0, 0(sp)
    ld t1, STATE(s1)
    seqz t0, t0
    seqz t1, t1
    beq t0, t1, .Lcopy
.Lswitch:
    mv a0, s0
    li a1, 1
    jal .Ldisable
.Lcopy:
    ld a0, STATE(s1)
    call free
    .irp off,0,8,16,24,32
        ld t1, \off(sp)
        sd t1, (STATE+\off)(s1)
    .endr
    mv a0, s0
    call aui_ime_rescale
    j .Lsuccess
.Loff:
    li a1, 1
    jal .Ldisable
    take STATE
    call free
    sw zero, FIELD(s1)
.Lsuccess:
    li a0, 1
    j .Lreturn
.Lmissing:
    li a0, 0
    j .Lreturn
.Lbad:
    li a0, -1
.Lreturn:
    restore_ime
endfunc aui_ime_focus
.text

internal aui_ime_rescale
    ime_base t0
    lw a1, ENTERED(t0)
    beqz a1, .Lret
    lw a1, FIELD(t0)
    beqz a1, .Lret
    li a1, 1
    sw a1, DIRTY(t0)
    lw a1, HOLD(t0)
    bnez a1, .Lret
    save_ime
    sw zero, DIRTY(s1)
    lw a1, ENABLED(s1)
    bnez a1, 1f
    li a1, 1
    sw a1, ENABLED(s1)
    input_req 1
1:  lw a1, FLAGS(s1)
    andi t0, a1, 2
    beqz t0, 2f
    andi a1, a1, -3
    sw a1, FLAGS(s1)
    li a1, 1
    sd a1, 0(sp)
    input_req 4
2:  ld a0, STATE(s1)
    beqz a0, 3f
    lw a1, (STATE+8)(s1)
    lw a2, (STATE+12)(s1)
    sd a0, 0(sp)
    sd a1, 8(sp)
    sd a2, 16(sp)
    input_req 3
3:  lw a1, FLAGS(s1)
    li a2, 0
    beqz a1, 4f
    li a1, 192
    li a2, 8
4:  sd a1, 0(sp)
    sd a2, 8(sp)
    input_req 5
    li a1, 0
    lw a2, SCALE(s0)
    addi a3, s1, STATE+16
    li a4, 120
    mv a6, sp
5:  lw a5, 0(a3)
    mul a5, a5, a4
    div a5, a5, a2
    li t0, 2
    bltu a1, t0, 6f
    sext.w a5, a5
    bnez a5, 6f
    li a5, 1
6:  sd a5, 0(a6)
    addi a6, a6, 8
    addi a3, a3, 4
    addi a1, a1, 1
    li t0, 4
    bltu a1, t0, 5b
    input_req 6
    input_req 7
    lw a1, COUNT(s1)
    addiw a1, a1, 1
    sw a1, COUNT(s1)
    restore_ime

.Lpreedit:
    ime_base t0
    sw a3, CUR_BEGIN(t0)
    sw a4, CUR_END(t0)
    addi a1, t0, PREEDIT
    j .Lstring
.Lcommit:
    ime_base t0
    addi a1, t0, COMMIT
.Lstring:
    save_ime
    mv s2, a1
    mv s3, a2
    ld a0, 0(s2)
    sd zero, 0(s2)
    call free
    beqz s3, 1f
    mv a0, s3
    call aui_utf8_length
    li t0, 4000
    bgtu a0, t0, .LstringFail
    mv a0, s3
    call strdup
    beqz a0, .LstringFail
    sd a0, 0(s2)
    j 1f
.LstringFail:
    li a1, 1
    sw a1, INVALID_BATCH(s1)
1:  restore_ime
.Ldelete:
    ime_base t0
    sw a2, DELETE(t0)
    sw a3, (DELETE+4)(t0)
    ret
.Ldone:
    save_ime
    mv s2, a2
    lw a3, ENABLED(s1)
    beqz a3, .Lclear
    lw a3, MIN_SERIAL(s1)
    subw a3, s2, a3
    bltz a3, .Lclear
    lw a3, COUNT(s1)
    subw a3, s2, a3
    snez a3, a3
    sw a3, HOLD(s1)
    lw a3, INVALID_BATCH(s1)
    bnez a3, .LfailedBatch
    mv a1, s2
    jal .Lpublish
    j .Lclear
.LfailedBatch:
    li a1, 10
    call aui_queue_event
.Lclear:
    mv a0, s0
    jal .Ldiscard
    lw a3, DIRTY(s1)
    beqz a3, 1f
    mv a0, s0
    call aui_ime_rescale
1:  restore_ime

/* Serialize into one packet. Use only naturally aligned word accesses
 * for the 32-bit fields after the packet-length prefix. */
.Lpublish:
    save_ime
    mv s2, a1
    li s3, 0
    li s4, 0
    ld a0, COMMIT(s1)
    beqz a0, 1f
    call strlen
    mv s3, a0
1:  ld a0, PREEDIT(s1)
    beqz a0, 2f
    call strlen
    mv s4, a0
2:
#ifdef AUI_PLATFORM_WLREPEAT
    li t0, R_COMPOSING
    add t0, t0, s0
    sw s4, 0(t0)
    beqz s4, 3f
    li t0, WAIT_BASE
    add t0, t0, s0
    sd zero, 0(t0)
3:
#endif
    add s5, s3, s4
    addi s5, s5, 34
    addi a0, s5, 8
    li a1, 1
    call calloc
    beqz a0, 5f
    mv s6, a0
    sd s5, 0(s6)
    lw t0, FIELD(s1)
    sw t0, 8(s6)
    lw t0, DELETE(s1)
    sw t0, 12(s6)
    lw t0, (DELETE+4)(s1)
    sw t0, 16(s6)
    lw t0, CUR_BEGIN(s1)
    sw t0, 20(s6)
    lw t0, CUR_END(s1)
    sw t0, 24(s6)
    sw s3, 28(s6)
    sw s4, 32(s6)
    sw s2, 36(s6)
    beqz s3, 4f
    addi a0, s6, 40
    ld a1, COMMIT(s1)
    mv a2, s3
    call memcpy
4:  beqz s4, 6f
    addi a0, s6, 41
    add a0, a0, s3
    ld a1, PREEDIT(s1)
    mv a2, s4
    call memcpy
6:  mv a0, s0
    li a1, 11
    mv a2, s6
    call aui_packet_push
    j 7f
5:  mv a0, s0
    li a1, 10
    call aui_queue_event
7:  restore_ime
