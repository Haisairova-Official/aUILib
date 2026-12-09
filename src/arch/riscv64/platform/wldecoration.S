/* xdg-decoration v1. Keep optional state offsets within a signed imm12. */
#include "../abi.inc"
#include "../../../platform/wlstate.inc"
#include "../../../platform/wldecoration.inc"

.macro base dst
    li \dst, D_MANAGER
    add \dst, \dst, a0
.endm
.macro save_dec
    addi sp, sp, -64
    sd s0, 32(sp)
    sd s1, 40(sp)
    sd s2, 48(sp)
    sd ra, 56(sp)
    mv s0, a0
    base s1
.endm
.macro restore_dec
    ld s0, 32(sp)
    ld s1, 40(sp)
    ld s2, 48(sp)
    ld ra, 56(sp)
    addi sp, sp, 64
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

internal aui_dec_global
    ld t0, TOP(a0)
    bnez t0, .Lret
    base t0
    ld t1, 0(t0)
    bnez t1, .Lret
    lbu t1, 0(a2)
    li t2, 'z'
    bne t1, t2, .Lret
    save_dec
    mv s2, a1
    mv a0, a2
    lla a1, .Lmanager_name
    call strcmp
    bnez a0, 1f
    ld a0, REG(s0)
    lla a2, .Lmanager
    ld t0, 0(a2)
    sd s2, 0(sp)
    sd t0, 8(sp)
    li t1, 1
    sd t1, 16(sp)
    sd zero, 24(sp)
    req 0,1
    sd a0, 0(s1)
    sw s2, D_ID-D_MANAGER(s1)
1:  restore_dec
.Lret:
    ret

internal aui_dec_attach
    save_dec
    ld a0, 0(s1)
    beqz a0, 1f
    ld t0, TOP(s0)
    sd zero, 0(sp)
    sd t0, 8(sp)
    lla a2, .Ldecoration
    req 1,1
    beqz a0, 2f
    sd a0, D_PROTO-D_MANAGER(s1)
    lla a1, .Llistener
    mv a2, s0
    call wl_proxy_add_listener
    bltz a0, 2f
    ld a0, D_PROTO-D_MANAGER(s1)
    li t0, 2
    sd t0, 0(sp)
    req 1
1:  li a0, 1
    j 3f
2:  li a0, 0
3:  restore_dec

/* A global removal has no effect on an existing decoration. */
internal aui_dec_remove
    base t0
    lw t1, D_ID-D_MANAGER(t0)
    bne t1, a1, .Lret
    save_dec
    j .Lmanager_drop
internal aui_dec_dispose
    save_dec
    ld a0, D_PROTO-D_MANAGER(s1)
    beqz a0, .Lmanager_drop
    sd zero, D_PROTO-D_MANAGER(s1)
    req 0,0,1
.Lmanager_drop:
    sw zero, D_ID-D_MANAGER(s1)
    ld a0, 0(s1)
    beqz a0, 1f
    sd zero, 0(s1)
    req 0,0,1
1:  restore_dec

.Lconfigure_mode:
    addiw t0, a2, -1
    li t1, 1
    bgtu t0, t1, .Lret
    base t0
    lw t1, D_PENDING-D_MANAGER(t0)
    andi t1, t1, -4
    or t1, t1, a2
    sw t1, D_PENDING-D_MANAGER(t0)
    ret
internal aui_dec_toplevel
    blez a2, 1f
    sw a2, WIDTH(a0)
1:  blez a3, 2f
    sw a3, HEIGHT(a0)
2:  base t0
    lw t1, D_PENDING-D_MANAGER(t0)
    andi t1, t1, 3
    beqz a4, .Lstore
    ld a2, 0(a4)
    ld a3, 16(a4)
    srli a2, a2, 2
    beqz a2, .Lstore
.Lstate:
    lw a4, 0(a3)
    li t2, 1
    bne a4, t2, 1f
    ori t1, t1, 4
1:  li t2, 2
    bne a4, t2, 2f
    ori t1, t1, 8
2:  li t2, 4
    bne a4, t2, 3f
    ori t1, t1, 16
3:  addi a3, a3, 4
    addi a2, a2, -1
    bnez a2, .Lstate
.Lstore:
    sw t1, D_PENDING-D_MANAGER(t0)
    ret

function aui_window_decoration
    beqz a0, .Linvalid
    ld t0, TOP(a0)
    beqz t0, .Linvalid
    base t0
#ifdef AUI_PLATFORM_WLPOPUP
    lbu t1, WG_POPUP-D_MANAGER(t0)
    bnez t1, .Linvalid
#endif
    li t1, -1
    beq a1, t1, .Lquery
    li t1, 2
    bgtu a1, t1, .Linvalid
    lw t1, D_POLICY-D_MANAGER(t0)
    sw a1, D_POLICY-D_MANAGER(t0)
    ld t2, D_PROTO-D_MANAGER(t0)
    beqz t2, .Lquery
    xor t1, t1, a1
    andi t1, t1, 1
    beqz t1, .Lquery
    save_dec
    mv a0, t2
    andi a1, a1, 1
    li a2, 2
    subw a1, a2, a1
    sd a1, 0(sp)
    req 1
    mv t0, s1
    call .Lquery
    restore_dec
.Lquery:
    lw a0, D_APPLIED-D_MANAGER(t0)
    ld t1, D_PROTO-D_MANAGER(t0)
    beqz t1, .Lpolicy
    ori a0, a0, 32
    andi t1, a0, 3
    bnez t1, .Lpolicy
    ori a0, a0, 64
    ret
.Lpolicy:
    andi a0, a0, -2
    andi t1, a0, 10
    bnez t1, 1f
    lw t1, D_POLICY-D_MANAGER(t0)
    li t2, 2
    beq t1, t2, 1f
    ori a0, a0, 1
1:  ret
.Linvalid:
    li a0, -1
    ret
endfunc aui_window_decoration
