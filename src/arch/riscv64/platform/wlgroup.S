#include "../abi.inc"
#include "../../../platform/wlstate.inc"
.hidden aui_group_create
function aui_window_child
    beqz a0, 1f
    mv a5, a0
    mv a0, a1
    mv a1, a2
    mv a2, a3
    mv a3, a4
    mv a4, a5
    li a5, 0
    tail aui_group_create
1:  ret
endfunc aui_window_child
function aui_window_parent
    beqz a0, 1f
    li t0, WG_PARENT
    add a0, a0, t0
    ld a0, 0(a0)
    beqz a0, 1f
    add t0, a0, t0
    lbu t1, 24(t0)
    beqz t1, 1f
    li a0, 0
1:  ret
endfunc aui_window_parent
.text
internal aui_group_connect
    bnez a1, 1f
    li a0, 0
    tail wl_display_connect
1:  li t0, WG_PARENT
    add t1, t0, a1
    add t2, t0, a0
    lbu t3, 28(t1)
    beqz t3, .Lbad
    lw t3, CLOSED(a1)
    bnez t3, .Lbad
#ifdef AUI_PLATFORM_WLPOPUP
    beqz a2, 3f
    ld t3, 8(t1)
2:  beqz t3, 4f
    add t3, t3, t0
    lbu t4, 25(t3)
    bnez t4, .Lbad
    ld t3, 16(t3)
    j 2b
3:  lbu t4, 25(t1)
    bnez t4, .Lbad
    j 5f
4:  li t4, 1
    sb t4, 25(t2)
#endif
5:  ld t3, 8(t1)
    sd t3, 16(t2)
    sd a1, 0(t2)
    sd a0, 8(t1)
    ld a0, DISPLAY(a1)
    ret
.Lbad:
    li a0, 0
    ret
internal aui_group_retire
    li t0, WG_PARENT
    add t1, a0, t0
    ld a2, 8(t1)
    beqz a2, 5f
    li t2, 1
    sb t2, 24(t1)
    sw t2, CLOSED(a0)
1:  sw t2, CLOSED(a2)
    add t1, a2, t0
    ld a3, 8(t1)
    bnez a3, 3f
2:  ld a3, 16(t1)
    bnez a3, 3f
    ld a2, 0(t1)
    add t1, a2, t0
    bne a2, a0, 2b
    li a0, 0
    ret
3:  mv a2, a3
    j 1b
5:  li a0, 1
    ret
internal aui_group_drop
    li t0, WG_PARENT
    add t0, a2, t0
    ld t0, 0(t0)
    beqz t0, .Llocal
    li t0, WM
    beq a1, t0, .Ldestroy
    li t0, VP
    bltu a1, t0, .Llocal
    li t0, PTRDEV
    bltu a1, t0, .Ldestroy
    li t0, CUR
    beq a1, t0, .Ldestroy
#ifdef AUI_PLATFORM_WLREPEAT
    li t0, SEAT_VERSION
    add t0, t0, a2
    lw t0, 0(t0)
    sltiu t0, t0, 3
    bnez t0, .Llocal
    addi a1, a1, -PTRDEV
    seqz a1, a1
    j 1f
#endif
.Llocal:
    tail wl_proxy_destroy
.Ldestroy:
    li a1, 0
1:  li a2, 0
    li a3, 1
    li a4, 1
    li a5, 0
    tail wl_proxy_marshal_array_flags
internal aui_group_release
    li t0, WG_PARENT
    add t1, a0, t0
    ld a1, 0(t1)
    bnez a1, 1f
    ld a0, DISPLAY(a0)
    beqz a0, 4f
    tail wl_display_disconnect
1:  add t2, a1, t0
    addi a2, t2, 8
2:  ld a3, 0(a2)
    beq a3, a0, 3f
    add a2, a3, t0
    addi a2, a2, 16
    j 2b
3:  ld a3, 16(t1)
    sd a3, 0(a2)
    ld a3, 8(t2)
    bnez a3, .Lflush
    lbu a3, 24(t2)
    beqz a3, .Lflush
    mv a0, a1
    tail aui_window_destroy
.Lflush:
    ld a0, DISPLAY(a0)
    tail wl_display_flush
4:  ret
