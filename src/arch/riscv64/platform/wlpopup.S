#include "../abi.inc"
#include "../../../platform/wlstate.inc"
#include "../../../platform/wlgroup_popup.inc"
function aui_window_popup
    beqz a0, .Lbad
    beqz a1, .Lbad
    lw t0, WIDTH(a0)
    lw t1, HEIGHT(a0)
    lw t2, 0(a1)
    lw t3, 4(a1)
    bltu t0, t2, .Lbad
    bltu t1, t3, .Lbad
    sub t0, t0, t2
    sub t1, t1, t3
    lw t2, 8(a1)
    lw t3, 12(a1)
    blez t2, .Lbad
    blez t3, .Lbad
    bgtu t2, t0, .Lbad
    bgtu t3, t1, .Lbad
    mv a4, a0
    mv a5, a1
    li a0, 0
    li a1, 0
    tail aui_group_create
.Lbad:
    li a0, 0
    ret
endfunc aui_window_popup
.text
.macro popup_req op,iface=0,drop=0
    li a1, \op
.if \iface == 0
    li a2, 0
.endif
    li a3, 1
    li a4, \drop
    mv a5, sp
    call wl_proxy_marshal_array_flags
.endm
internal aui_popup_setup
    addi sp, sp, -64
    sd ra, 32(sp)
    sd s0, 40(sp)
    sd s1, 48(sp)
    sd s2, 56(sp)
    mv s0, a0
    mv s1, a1
    sd zero, 0(sp)
    ld a0, WM(s0)
    lla a2, aui_group_positioner
    popup_req 1, 1
    beqz a0, .Lfinish
    mv s2, a0
    lw t0, WIDTH(s0)
    lw t1, HEIGHT(s0)
    sd t0, 0(sp)
    sd t1, 8(sp)
    popup_req 1
    lw t0, 0(s1)
    lw t1, 4(s1)
    lw t2, 8(s1)
    lw t3, 12(s1)
    sd t0, 0(sp)
    sd t1, 8(sp)
    sd t2, 16(sp)
    sd t3, 24(sp)
    mv a0, s2
    popup_req 2
    /* Anchor bottom-left, gravity bottom-right, allow slide and flip. */
    li t0, 6
    sw t0, 0(sp)
    mv a0, s2
    popup_req 3
    li t0, 8
    sw t0, 0(sp)
    mv a0, s2
    popup_req 4
    li t0, 15
    sw t0, 0(sp)
    mv a0, s2
    popup_req 5
    li t0, WG_PARENT
    add t0, t0, s0
    ld t0, 0(t0)
    ld t0, XDG(t0)
    sd zero, 0(sp)
    sd t0, 8(sp)
    sd s2, 16(sp)
    ld a0, XDG(s0)
    lla a2, aui_group_popup
    popup_req 2, 1
    sd a0, TOP(s0)
    mv a0, s2
    popup_req 0, 0, 1
    ld a0, TOP(s0)
    beqz a0, .Lfinish
    lla a1, .Lpopup_listener
    mv a2, s0
    call wl_proxy_add_listener
    seqz a0, a0
.Lfinish:
    ld ra, 32(sp)
    ld s0, 40(sp)
    ld s1, 48(sp)
    ld s2, 56(sp)
    addi sp, sp, 64
    ret
.Lpopup_configure:
    blez a4, 1f
    blez a5, 1f
    sw a4, WIDTH(a0)
    sw a5, HEIGHT(a0)
1:  ret
.Lpopup_done:
    li a1, 1
    sw a1, CLOSED(a0)
    ret
