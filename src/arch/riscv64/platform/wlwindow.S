/* RV64GC LP64D. The window owns the connection, ring and both buffers.
 * Use word-sized accesses for caller-owned AuiWindowEvent (4-byte aligned). */
#include "../abi.inc"
#include "../../../platform/wlwindow.inc"
#include "../../../platform/wlstate.inc"

#ifdef AUI_PLATFORM_WLDECORATION
.hidden aui_decoration_top_type
.globl aui_decoration_top_type
.set aui_decoration_top_type,.Lxdg_toplevel
#endif
.section .data.rel.ro,"aw"
.balign 8
.Lw_globals: .quad wl_compositor_interface, wl_shm_interface, .Lxdg_wm_base, wl_seat_interface
    .quad .Lwp_viewporter, .Lwp_fractional_scale_manager_v1, .Lwp_cursor_shape_manager_v1
.Lw_registry: .quad .Lw_global, .Lw_remove
.Lw_wm: .quad .Lw_ping
.Lw_seat: .quad .Lw_caps
#ifdef AUI_PLATFORM_WLREPEAT
    .quad .Lw_noop
#endif
.Lw_xdg: .quad .Lw_configure
.Lw_top: .quad .Lw_size, .Lw_close
.Lw_scaleListener: .quad .Lw_scale
.Lw_buffer: .quad .Lw_release
.Lw_pointer: .quad .Lw_enter, .Lw_leave, .Lw_motion, .Lw_button, .Lw_axis
#ifdef AUI_PLATFORM_WLKEYBOARD
.hidden aui_key_listener
#elif defined(AUI_PLATFORM_WLCLIPBOARD)
.hidden aui_clip_listener
#endif
.section .rodata
.Lw_name: .asciz "aUILib"
.text
#ifdef AUI_HAS_WAIT
#include "wlwait.inc"
#endif

/* 0..47 are six union wl_argument slots. s0 holds the window pointer. */
.macro ww_save
    addi sp, sp, -128
    sd ra, 48(sp)
    sd s0, 56(sp)
    sd s1, 64(sp)
    sd s2, 72(sp)
    sd s3, 80(sp)
    sd s4, 88(sp)
    sd s5, 96(sp)
    sd s6, 104(sp)
    sd s7, 112(sp)
    mv s0, a0
.endm
.macro ww_done
    ld ra, 48(sp)
    ld s0, 56(sp)
    ld s1, 64(sp)
    ld s2, 72(sp)
    ld s3, 80(sp)
    ld s4, 88(sp)
    ld s5, 96(sp)
    ld s6, 104(sp)
    ld s7, 112(sp)
    addi sp, sp, 128
    ret
.endm
.macro ww_got sym
.Lww_got\@:
    auipc a2, %got_pcrel_hi(\sym)
    ld a2, %pcrel_lo(.Lww_got\@)(a2)
.endm
.macro ww_req op,new=0,drop=0,version=0
    li a1, \op
.if !\new
    li a2, 0
.endif
/* 0 = v1, 1 = negotiated seat version in s2, 2 = compositor version in t0. */
.if \version == 2
    mv a3, t0
.elseif \version
    mv a3, s2
.else
    li a3, 1
.endif
    li a4, \drop
    mv a5, sp
    call wl_proxy_marshal_array_flags
.endm
.macro ww_listen table,data=s0
    lla a1, \table
    mv a2, \data
    call wl_proxy_add_listener
.endm
.macro ww_make parent,op,iface,dest,fail
    ld a0, \parent(s0)
    sd zero, 0(sp)
    lla a2, \iface
    ww_req \op, 1
    beqz a0, \fail
    sd a0, \dest(s0)
.endm

.text
.hidden aui_queue_event
function aui_queue_event
    lw a2, HEAD(a0)
    lw a3, TAIL(a0)
    addi a4, a3, 1
    andi a4, a4, 127
    bne a4, a2, 1f
    sw a3, HEAD(a0)
#ifdef AUI_PLATFORM_WLFRAME
    lbu t0, FRAME_QUEUED(a0)
    beqz t0, 8f
    li t0, 2
    sb t0, FRAME_QUEUED(a0)
8:
#endif
    sw zero, SERIAL(a0)
#if defined(AUI_PLATFORM_WLCLIPBOARD) || defined(AUI_PLATFORM_WLREPEAT)
    li t0, 4096
    add t0, a0, t0
#endif
#ifdef AUI_PLATFORM_WLCLIPBOARD
    sw zero, CLIP_SERIAL-4096(t0)
#endif
#ifdef AUI_PLATFORM_WLREPEAT
    sd zero, WAIT_BASE-4096(t0)
#endif
#ifdef AUI_PLATFORM_WLPAYLOAD
    addi sp, sp, -32
    sd ra, 0(sp)
    sd a0, 8(sp)
    sd a3, 16(sp)
    sd a4, 24(sp)
    call aui_packets_clear
    ld ra, 0(sp)
    ld a0, 8(sp)
    ld a3, 16(sp)
    ld a4, 24(sp)
    addi sp, sp, 32
#endif
    li a1, 10
1:  sw a4, TAIL(a0)
    lw a5, POS(a0)
    lw a6, POS+4(a0)
    lw a7, MODS(a0)
    slli a3, a3, 5
    add a0, a0, a3
    addi a0, a0, QUEUE
    sw a1, 0(a0)
    sw a5, 4(a0)
    sw a6, 8(a0)
    sw zero, 12(a0)
    sw zero, 16(a0)
    sw a7, 20(a0)
    sd zero, 24(a0)
    ret
endfunc aui_queue_event

.text
.Lw_global:
    ww_save
    mv s1, a1
    mv s2, a2
    mv s3, a3
    mv s4, a4
#ifdef AUI_PLATFORM_WAYLAND
    addi a0, s0, BLUR
    call aui_wl_global
#endif
#ifdef AUI_PLATFORM_WLDATA
    mv a0, s0
    mv a1, s2
    mv a2, s3
    mv a3, s4
    call aui_data_global
#endif
#ifdef AUI_PLATFORM_WLIME
    mv a0, s0
    mv a1, s2
    mv a2, s3
    call aui_ime_global
#endif
#ifdef AUI_PLATFORM_WLPARENT
    mv a0, s0
    mv a1, s2
    mv a2, s3
    call aui_parent_global
#endif
#ifdef AUI_PLATFORM_WLDECORATION
    mv a0, s0
    mv a1, s2
    mv a2, s3
    call aui_dec_global
#endif
    lla s5, .Lw_globals
    li s6, 0
1:  add s7, s5, s6
    ld s7, 0(s7)
    ld a1, 0(s7)
    mv a0, s3
    call strcmp
    beqz a0, 2f
    addi s6, s6, 8
    li t0, 56
    bltu s6, t0, 1b
    j 5f
2:  li t0, SEAT-COMP
    bne s6, t0, 3f
    mv a0, s0
    mv a1, s2
    mv a2, s4
    call .Lw_bind_seat
    j 5f
3:  add s5, s0, s6
    ld a0, COMP(s5)
    bnez a0, 5f
    ld t0, 0(s7)
    sd s2, 0(sp)
    sd t0, 8(sp)
    li t0, 1
#ifdef AUI_PLATFORM_WLFRAME
    bnez s6, 8f
    li t1, 4
    bltu s4, t1, 7f
    mv t0, t1
7:  sw t0, FRAME_VER(s0)
8:
#endif
    sd t0, 16(sp)
    sd zero, 24(sp)
    mv a0, s1
    mv a2, s7
#ifdef AUI_PLATFORM_WLFRAME
    ww_req 0, 1, 0, 2
#else
    ww_req 0, 1
#endif
    sd a0, COMP(s5)
    beqz a0, 5f
    li t0, WM-COMP
    bne s6, t0, 5f
    ww_listen .Lw_wm
5:  ww_done

.Lw_bind_seat:
    ww_save
    ld a4, SEAT(s0)
    beqz a4, 1f
    lw a4, SPARE_ID(s0)
    bnez a4, 9f
    sw a1, SPARE_ID(s0)
    sw a2, SPARE_VERSION(s0)
    j 9f
1:  sw a1, SEAT_ID(s0)
    sw a1, 0(sp)
#ifdef AUI_PLATFORM_WLREPEAT
    li s2, 4
    bgeu a2, s2, 2f
    mv s2, a2
2:  li t0, 4096
    add t0, s0, t0
    sw s2, SEAT_VERSION-4096(t0)
#else
    li s2, 1
#endif
    ld a0, REG(s0)
    ww_got wl_seat_interface
    ld t0, 0(a2)
    sd t0, 8(sp)
    sd s2, 16(sp)
    sd zero, 24(sp)
    ww_req 0, 1, 0, 1
    sd a0, SEAT(s0)
    beqz a0, 9f
    ww_listen .Lw_seat
#ifdef AUI_PLATFORM_WLDATA
    mv a0, s0
    call aui_data_attach
#endif
#ifdef AUI_PLATFORM_WLIME
    mv a0, s0
    call aui_ime_attach
#endif
9:  ww_done

.macro ww_forget off
    ld a0, \off(s0)
    sd zero, \off(s0)
    beqz a0, 8f
.if \off == CUR
    ww_req 0, 0, 1
.else
#ifdef AUI_PLATFORM_WLREPEAT
.if \off == KEYDEV || \off == PTRDEV
    lw t0, SEAT_VERSION-4096(s7)
    sltiu t0, t0, 3
    bnez t0, 7f
.if \off == KEYDEV
    ww_req 0, 0, 1
.else
    ww_req 1, 0, 1
.endif
    j 8f
7:
.endif
#endif
    call wl_proxy_destroy
.endif
8:
.endm
.Lw_remove:
    ww_save
    mv s1, a2
#ifdef AUI_PLATFORM_WAYLAND
    addi a0, s0, BLUR
    mv a1, s1
    call aui_wl_remove
#endif
#ifdef AUI_PLATFORM_WLDATA
    mv a0, s0
    mv a1, s1
    call aui_data_remove
#endif
#ifdef AUI_PLATFORM_WLIME
    mv a0, s0
    mv a1, s1
    call aui_ime_remove
#endif
#ifdef AUI_PLATFORM_WLPARENT
    mv a0, s0
    mv a1, s1
    call aui_parent_remove
#endif
#ifdef AUI_PLATFORM_WLDECORATION
    mv a0, s0
    mv a1, s1
    call aui_dec_remove
#endif
    lw t0, SPARE_ID(s0)
    bne t0, s1, 1f
    sw zero, SPARE_ID(s0)
1:  lw t0, SEAT_ID(s0)
    bne t0, s1, 9f
    sw zero, SEAT_ID(s0)
    mv a0, s0
    li a2, 0
    call .Lw_caps
    ww_forget SEAT
    mv a0, s0
    li a1, 10
    call aui_queue_event
    lw a1, SPARE_ID(s0)
    beqz a1, 9f
    sw zero, SPARE_ID(s0)
    lw a2, SPARE_VERSION(s0)
    mv a0, s0
    call .Lw_bind_seat
9:  ww_done

.Lw_ping:
    addi sp, sp, -16
    sd ra, 8(sp)
    sw a2, 0(sp)
    mv a0, a1
    ww_req 3
    ld ra, 8(sp)
    addi sp, sp, 16
    ret
.Lw_size:
#ifdef AUI_PLATFORM_WLDECORATION
    tail aui_dec_toplevel
#else
    blez a2, 1f
    sw a2, WIDTH(a0)
1:  blez a3, .Lw_noop
    sw a3, HEIGHT(a0)
#endif
.Lw_noop:
    ret
.Lw_close:
    li a1, 1
    sw a1, CLOSED(a0)
    ret
.Lw_configure:
    addi sp, sp, -32
    sd ra, 8(sp)
    sd a0, 16(sp)
    sw a2, 0(sp)
    mv a0, a1
    ww_req 4
    ld ra, 8(sp)
    ld a0, 16(sp)
    addi sp, sp, 32
    li a1, 1
#ifdef AUI_PLATFORM_WLDECORATION
    li t0, D_PENDING
    add t0, t0, a0
    lw t1, 0(t0)
    sw t1, 4(t0)
#endif
    sw a1, CONFIG(a0)
    tail aui_queue_event
.Lw_scale:
    addiw a3, a2, -1
    sltiu a3, a3, 960
    beqz a3, .Lw_noop
    sw a2, SCALE(a0)
#ifdef AUI_PLATFORM_WLIME
    addi sp, sp, -16
    sd ra, 0(sp)
    sd a0, 8(sp)
    call aui_ime_rescale
    ld ra, 0(sp)
    ld a0, 8(sp)
    addi sp, sp, 16
#endif
    lw a1, CONFIG(a0)
    beqz a1, .Lw_noop
    li a1, 1
    tail aui_queue_event

.Lw_caps:
    ww_save
    mv s1, a2
#ifdef AUI_PLATFORM_WLREPEAT
    li s7, 4096
    add s7, s0, s7
#endif
    andi t0, s1, 1
    bnez t0, .Lw_has_pointer
    sw zero, SERIAL(s0)
    ww_forget CUR
    ww_forget PTRDEV
#ifdef AUI_PLATFORM_WLGROUP
    li t0, WG_PTR
    add t0, t0, s0
    sb zero, 0(t0)
#endif
    j 1f
.Lw_has_pointer:
    ld a0, PTRDEV(s0)
    bnez a0, 1f
    ld a0, SEAT(s0)
    sd zero, 0(sp)
    ww_got wl_pointer_interface
#ifdef AUI_PLATFORM_WLREPEAT
    lw s2, SEAT_VERSION-4096(s7)
    ww_req 0, 1, 0, 1
#else
    ww_req 0, 1
#endif
    beqz a0, 1f
    sd a0, PTRDEV(s0)
    ww_listen .Lw_pointer
    ld a0, CURM(s0)
    beqz a0, 1f
    ld t0, PTRDEV(s0)
    sd t0, 8(sp)
    ww_make CURM, 1, .Lwp_cursor_shape_device_v1, CUR, 1f
1:
#if defined(AUI_PLATFORM_WLKEYBOARD) || defined(AUI_PLATFORM_WLCLIPBOARD)
    andi t0, s1, 2
    bnez t0, .Lw_has_keyboard
    ld a0, KEYDEV(s0)
    beqz a0, 2f
    ww_forget KEYDEV
#ifdef AUI_PLATFORM_WLGROUP
    li t0, WG_KEY
    add t0, t0, s0
    sb zero, 0(t0)
#endif
#ifdef AUI_PLATFORM_WLCLIPBOARD
    mv a0, s0
    call aui_clip_blur
#endif
#ifdef AUI_PLATFORM_WLKEYBOARD
    ld a0, XKB(s0)
    sd zero, XKB(s0)
    call xkb_state_unref
    sw zero, MODS(s0)
#ifdef AUI_PLATFORM_WLREPEAT
    sd zero, WAIT_BASE-4096(s7)
    sw zero, R_RATE-4096(s7)
#endif
    mv a0, s0
    li a1, 7
    call aui_queue_event
#endif
    j 2f
.Lw_has_keyboard:
    ld a0, KEYDEV(s0)
    bnez a0, 2f
    ld a0, SEAT(s0)
    sd zero, 0(sp)
    ww_got wl_keyboard_interface
#ifdef AUI_PLATFORM_WLREPEAT
    lw s2, SEAT_VERSION-4096(s7)
    ww_req 1, 1, 0, 1
#else
    ww_req 1, 1
#endif
    beqz a0, 2f
    sd a0, KEYDEV(s0)
#ifdef AUI_PLATFORM_WLKEYBOARD
    ww_listen aui_key_listener
#else
    ww_listen aui_clip_listener
#endif
#endif
2:  ww_done

.Lw_enter:
#ifdef AUI_PLATFORM_WLGROUP
    ld t0, SURF(a0)
    xor t0, t0, a3
    seqz t0, t0
    li t1, WG_PTR
    add t1, t1, a0
    sb t0, 0(t1)
    beqz t0, .Lw_noop
#endif
    ww_save
    mv s1, a4
    mv s2, a5
    ld a0, CUR(s0)
    beqz a0, 1f
    sw a2, 0(sp)
    li t0, 1
    sw t0, 8(sp)
    ww_req 1
1:  mv a0, s0
    mv a3, s1
    mv a4, s2
    call .Lw_motion
    ww_done
.Lw_motion:
#ifdef AUI_PLATFORM_WLGROUP
    li t0, WG_PTR
    add t0, t0, a0
    lbu t0, 0(t0)
    beqz t0, .Lw_noop
#endif
    lw a5, SCALE(a0)
    mul a3, a3, a5
    mul a4, a4, a5
    li a6, 30720
    div a3, a3, a6
    div a4, a4, a6
    sw a3, POS(a0)
    sw a4, POS+4(a0)
    li a1, 3
    tail aui_queue_event
.Lw_leave:
#ifdef AUI_PLATFORM_WLGROUP
    ld t0, SURF(a0)
    bne t0, a3, .Lw_noop
    li t0, WG_PTR
    add t0, t0, a0
    sb zero, 0(t0)
#endif
    sw zero, SERIAL(a0)
    li a1, 8
    tail aui_queue_event
.Lw_button:
#ifdef AUI_PLATFORM_WLGROUP
    li t0, WG_PTR
    add t0, t0, a0
    lbu t0, 0(t0)
    beqz t0, .Lw_noop
#endif
    sw zero, SERIAL(a0)
    beqz a5, 1f
    sw a2, SERIAL(a0)
#ifdef AUI_PLATFORM_WLCLIPBOARD
    li t0, 4096
    add t0, t0, a0
    sw a2, CLIP_SERIAL-4096(t0)
#endif
1:  addi sp, sp, -32
    sd ra, 0(sp)
    sw a4, 8(sp)
    sw a5, 12(sp)
    sw a2, 16(sp)
    li a1, 4
    call aui_queue_event
    lw a4, 8(sp)
    lw a5, 12(sp)
    lw a2, 16(sp)
    ld ra, 0(sp)
    addi sp, sp, 32
    sw a2, 28(a0)
    sw a5, 12(a0)
    sw a4, 16(a0)
    ret
.Lw_axis:
#ifdef AUI_PLATFORM_WLGROUP
    li t0, WG_PTR
    add t0, t0, a0
    lbu t0, 0(t0)
    beqz t0, .Lw_noop
#endif
    addi sp, sp, -16
    sd ra, 0(sp)
    sw a3, 8(sp)
    sw a4, 12(sp)
    li a1, 5
    call aui_queue_event
    lw a3, 8(sp)
    lw a4, 12(sp)
    ld ra, 0(sp)
    addi sp, sp, 16
    sw a4, 12(a0)
    sw a3, 16(a0)
    ret

#ifdef AUI_PLATFORM_WLGROUP
function aui_window_create
    li a4, 0
    li a5, 0
    tail aui_group_create
endfunc aui_window_create
.hidden aui_group_create
#define WIN_CREATE aui_group_create
#else
#define WIN_CREATE aui_window_create
#endif
function WIN_CREATE
    ww_save
#ifdef AUI_PLATFORM_WLGROUP
    mv s5, a4
    mv s6, a5
#endif
    mv s1, a0
    mv s2, a1
    mv s3, a2
    mv s4, a3
    addiw t0, a2, -1
    addiw t1, a3, -1
    or t0, t0, t1
    srli t0, t0, 14
    bnez t0, .Lw_null
    li a0, 1
    li a1, WINDOW_BYTES
    call calloc
    beqz a0, .Lw_null
    mv s0, a0
    sw s3, WIDTH(s0)
    sw s4, HEIGHT(s0)
    li t0, 120
    sw t0, SCALE(s0)
#ifdef AUI_PLATFORM_WLGROUP
    mv a1, s5
    mv a2, s6
    call aui_group_connect
#else
    li a0, 0
    call wl_display_connect
#endif
    beqz a0, .Lw_failed
    sd a0, DISPLAY(s0)
    ww_got wl_registry_interface
    sd zero, 0(sp)
    ww_req 1, 1
    beqz a0, .Lw_failed
    sd a0, REG(s0)
    ww_listen .Lw_registry
    ld a0, DISPLAY(s0)
    call wl_display_roundtrip
    bltz a0, .Lw_failed
    ld a0, WM(s0)
    beqz a0, .Lw_failed
    ld a0, SHM(s0)
    beqz a0, .Lw_failed
    ld a0, COMP(s0)
    beqz a0, .Lw_failed
    ww_got wl_surface_interface
    sd zero, 0(sp)
#ifdef AUI_PLATFORM_WLFRAME
    lw t0, FRAME_VER(s0)
    ww_req 0, 1, 0, 2
#else
    ww_req 0, 1
#endif
    beqz a0, .Lw_failed
    sd a0, SURF(s0)
    sd a0, 8(sp)
    ww_make WM, 2, .Lxdg_surface, XDG, .Lw_failed
    ww_listen .Lw_xdg
#ifdef AUI_PLATFORM_WLPOPUP
    beqz s6, .Lw_top_create
    mv a0, s0
    mv a1, s6
    call aui_popup_setup
    beqz a0, .Lw_failed
    j .Lw_role_ready
.Lw_top_create:
#endif
    ww_make XDG, 1, .Lxdg_toplevel, TOP, .Lw_failed
    ww_listen .Lw_top
#ifdef AUI_PLATFORM_WLDECORATION
    mv a0, s0
    call aui_dec_attach
    beqz a0, .Lw_failed
#endif
#ifdef AUI_PLATFORM_WLGROUP
    beqz s5, .Lw_title
    ld t0, TOP(s5)
    sd t0, 0(sp)
    ld a0, TOP(s0)
    ww_req 1
.Lw_title:
#endif
    bnez s1, 1f
    lla s1, .Lw_name
1:  bnez s2, 2f
    lla s2, .Lw_name
2:  sd s1, 0(sp)
    ld a0, TOP(s0)
    ww_req 2
    sd s2, 0(sp)
    ld a0, TOP(s0)
    ww_req 3
.Lw_role_ready:
    ld a0, VP(s0)
    beqz a0, 3f
    ld a0, SCALEM(s0)
    beqz a0, 3f
    ld t0, SURF(s0)
    sd t0, 8(sp)
    ww_make VP, 1, .Lwp_viewport, VIEW, .Lw_failed
    ww_make SCALEM, 1, .Lwp_fractional_scale_v1, FRAC, .Lw_failed
    ww_listen .Lw_scaleListener
3:  ld a0, SURF(s0)
    ww_req 6
    ld a0, DISPLAY(s0)
    call wl_display_roundtrip
    bltz a0, .Lw_failed
    mv a0, s0
    j 4f
.Lw_failed:
    mv a0, s0
    call aui_window_destroy
.Lw_null:
    li a0, 0
4:  ww_done
endfunc WIN_CREATE

function aui_window_poll
    ww_save
    mv s1, a1
    mv s2, a2
    beqz s0, .Lw_lost
    beqz s1, .Lw_lost
#ifdef AUI_PLATFORM_WLPAYLOAD
    li s7, 4096
    add s7, s0, s7
    ld a0, CURRENT_PACKET-4096(s7)
    sd zero, CURRENT_PACKET-4096(s7)
    call free
#endif
    ld a0, DISPLAY(s0)
    call wl_display_dispatch_pending
    bltz a0, .Lw_lost
#ifdef AUI_HAS_WAIT
    lw t0, HEAD(s0)
    lw t1, TAIL(s0)
    li a1, 0
    bne t0, t1, 1f
    lw t0, CLOSED(s0)
    bnez t0, 1f
    mv a1, s2
1:  mv a0, s0
    call aui_wait_once
    bltz a0, .Lw_lost
#else
    li s3, 0
#endif
.Lw_pop:
    lw t0, CLOSED(s0)
    bnez t0, .Lw_closing
    lw a2, HEAD(s0)
    lw a3, TAIL(s0)
    bne a2, a3, .Lw_deliver
#ifdef AUI_HAS_WAIT
    j .Lw_timeout
#else
    bnez s3, .Lw_timeout
    li s3, 1
    ld a0, DISPLAY(s0)
    call wl_display_get_fd
    sw a0, 0(sp)
    sw s3, 4(sp)
    ld a0, DISPLAY(s0)
    call wl_display_flush
    bgez a0, 1f
    call __errno_location
    lw t0, 0(a0)
    li t1, 11
    bne t0, t1, .Lw_lost
    li t0, 5
    sw t0, 4(sp)
1:  mv a0, sp
    li a1, 1
    mv a2, s2
    call poll
    beqz a0, .Lw_timeout
    bltz a0, .Lw_interrupt
    lhu t0, 6(sp)
    ld a0, DISPLAY(s0)
    andi t1, t0, 1
    bnez t1, 2f
    andi t1, t0, 4
    beqz t1, .Lw_lost
    call wl_display_flush
    j .Lw_timeout
2:  call wl_display_dispatch
    bltz a0, .Lw_lost
    j .Lw_pop
.Lw_interrupt:
    call __errno_location
    lw t0, 0(a0)
    li t1, 4
    bne t0, t1, .Lw_lost
    j .Lw_timeout
#endif
.Lw_closing:
    li t0, 2
    sw t0, 0(s1)
    sw zero, 4(s1)
    sw zero, 8(s1)
    sw zero, 12(s1)
    sw zero, 16(s1)
    sw zero, 20(s1)
    sw zero, 24(s1)
    sw zero, 28(s1)
    j .Lw_got
.Lw_deliver:
#ifdef AUI_PLATFORM_WLFRAME
    lbu t0, FRAME_QUEUED(s0)
    li t1, 2
    bne t0, t1, 8f
    li t0, 21
    lw t1, FRAME_TIME(s0)
    sw t0, 0(s1)
    sw zero, 4(s1)
    sw zero, 8(s1)
    sw zero, 12(s1)
    sw t1, 16(s1)
    sw zero, 20(s1)
    sw zero, 24(s1)
    sw zero, 28(s1)
    sb zero, FRAME_QUEUED(s0)
    j .Lw_got
8:
#endif
#ifdef AUI_PLATFORM_WLPAYLOAD
    slli t0, a2, 3
    add t0, t0, s7
    ld t1, PAYLOADS-4096(t0)
    sd zero, PAYLOADS-4096(t0)
    sd t1, CURRENT_PACKET-4096(s7)
#endif
    addi a3, a2, 1
    andi a3, a3, 127
    sw a3, HEAD(s0)
    slli a2, a2, 5
    add a2, a2, s0
    addi a2, a2, QUEUE
    lw a0, 0(a2)
    lw a1, 4(a2)
    lw a3, 8(a2)
    lw a4, 12(a2)
    sw a0, 0(s1)
    sw a1, 4(s1)
    sw a3, 8(s1)
    sw a4, 12(s1)
#ifdef AUI_PLATFORM_WLFRAME
    li t0, 21
    bne a0, t0, 8f
    sb zero, FRAME_QUEUED(s0)
8:
#endif
    lw a0, 16(a2)
    lw a1, 20(a2)
    lw a3, 24(a2)
    lw a4, 28(a2)
    sw a0, 16(s1)
    sw a1, 20(s1)
    sw a3, 24(s1)
    sw a4, 28(s1)
.Lw_got:
    li a0, 1
    j .Lw_polled
.Lw_lost:
    li a0, -1
    j .Lw_polled
.Lw_timeout:
    li a0, 0
.Lw_polled:
    ww_done
endfunc aui_window_poll

.text
.Lw_release:
    sw zero, 24(a0)
    ld a0, 40(a0)
    lw a1, WAITING(a0)
    beqz a1, .Lw_noop
    sw zero, WAITING(a0)
    li a1, 9
    tail aui_queue_event
.Lw_free_slot:
    ww_save
    ld a0, 0(s0)
    beqz a0, 1f
    ww_req 0, 0, 1
    sd zero, 0(s0)
1:  ld a0, 8(s0)
    beqz a0, 2f
    ld a1, 16(s0)
    call munmap
    sd zero, 8(s0)
2:  ww_done

.macro ww_dim off,reg
    lw t0, \off(s0)
    addiw t1, t0, -1
    srli t1, t1, 14
    bnez t1, .Lw_begin_fail
    mul t0, t0, t2
    addi t0, t0, 60
    divu \reg, t0, t3
    addi t1, \reg, -1
    srli t1, t1, 14
    bnez t1, .Lw_begin_fail
.endm
function aui_window_begin
    ww_save
    mv s1, a1
    beqz s0, .Lw_begin_fail
    beqz s1, .Lw_begin_fail
    ld t0, ACTIVE(s0)
    bnez t0, .Lw_begin_fail
    lw t0, CONFIG(s0)
    beqz t0, .Lw_wait
#ifdef AUI_PLATFORM_WLDECORATION
    li t0, D_PROTO
    add t0, t0, s0
    ld t1, 0(t0)
    beqz t1, 7f
    lw t1, D_APPLIED-D_PROTO(t0)
    andi t1, t1, 3
    beqz t1, .Lw_wait
7:
#endif
    addi s2, s0, SLOTS
#ifdef AUI_PLATFORM_WLFRAME
    lbu t0, FRAME_NEXT(s0)
    beqz t0, 8f
    lw t0, 48+24(s2)
    bnez t0, 8f
    addi s2, s2, 48
    j 1f
8:
#endif
    lw t0, 24(s2)
    beqz t0, 1f
    addi s2, s2, 48
    lw t0, 24(s2)
    beqz t0, 1f
    li t0, 1
    sw t0, WAITING(s0)
.Lw_wait:
    li a0, 0
    j .Lw_begun
1:  lw t2, SCALE(s0)
    li t3, 120
    ww_dim WIDTH, s3
    ww_dim HEIGHT, s4
    ld t0, 0(s2)
    beqz t0, 2f
    lw t0, 28(s2)
    bne t0, s3, 2f
    lw t0, 32(s2)
    beq t0, s4, .Lw_reuse
2:  mv a0, s2
    call .Lw_free_slot
    sw s3, 28(s2)
    sw s4, 32(s2)
    sd s0, 40(s2)
    mul t0, s3, s4
    slli t0, t0, 2
    sd t0, 16(s2)
    lla a0, .Lw_name
    li a1, 1
    call memfd_create
    bltz a0, .Lw_begin_fail
    mv s5, a0
    ld a1, 16(s2)
    call ftruncate
    bnez a0, .Lw_fd_fail
    li a0, 0
    ld a1, 16(s2)
    li a2, 3
    li a3, 1
    mv a4, s5
    li a5, 0
    call mmap
    li t0, -1
    beq a0, t0, .Lw_fd_fail
    sd a0, 8(s2)
    ld a0, SHM(s0)
    sd zero, 0(sp)
    sd s5, 8(sp)
    ld t0, 16(s2)
    sd t0, 16(sp)
    ww_got wl_shm_pool_interface
    ww_req 0, 1
    mv s6, a0
    mv a0, s5
    call close
    beqz s6, .Lw_begin_fail
    mv a0, s6
    sd zero, 0(sp)
    sd zero, 8(sp)
    sd s3, 16(sp)
    sd s4, 24(sp)
    slli t0, s3, 2
    sd t0, 32(sp)
    sd zero, 40(sp)
    ww_got wl_buffer_interface
    ww_req 0, 1
    sd a0, 0(s2)
    mv a0, s6
    ww_req 1, 0, 1
    ld a0, 0(s2)
    beqz a0, .Lw_begin_fail
    ww_listen .Lw_buffer, s2
.Lw_reuse:
    sd s2, ACTIVE(s0)
#ifdef AUI_PLATFORM_WLFRAME
    addi t0, s0, SLOTS
    sub t0, t0, s2
    seqz t0, t0
    sb t0, FRAME_NEXT(s0)
#endif
    ld t0, 8(s2)
    sd t0, 0(s1)
    sw s3, 8(s1)
    sw s4, 12(s1)
    sw s3, 16(s1)
    li a0, 1
    j .Lw_begun
.Lw_fd_fail:
    mv a0, s5
    call close
.Lw_begin_fail:
    li a0, -1
.Lw_begun:
    ww_done
endfunc aui_window_begin

function aui_window_present
    ww_save
    beqz s0, .Lw_bad_present
    ld s1, ACTIVE(s0)
    beqz s1, .Lw_bad_present
    sd zero, ACTIVE(s0)
    li t0, 1
    sw t0, 24(s1)
    ld a0, VIEW(s0)
    beqz a0, 1f
    lw t0, WIDTH(s0)
    lw t1, HEIGHT(s0)
    sd t0, 0(sp)
    sd t1, 8(sp)
    ww_req 2
1:
#ifdef AUI_PLATFORM_WAYLAND
    addi a0, s0, BLUR
    ld a1, COMP(s0)
    ld a2, SURF(s0)
    lw a3, WIDTH(s0)
    lw a4, HEIGHT(s0)
    lw a5, GLASS(s0)
    call aui_wl_apply
#endif
    ld a0, SURF(s0)
    ld t0, 0(s1)
    sd t0, 0(sp)
    sd zero, 8(sp)
    sd zero, 16(sp)
    ww_req 1
#ifdef AUI_PLATFORM_WLFRAME
    lbu t0, FRAME_SENT(s0)
    sb zero, FRAME_SENT(s0)
    bnez t0, 8f
#endif
    ld a0, SURF(s0)
    sd zero, 0(sp)
    sd zero, 8(sp)
    lw t0, WIDTH(s0)
    lw t1, HEIGHT(s0)
    sd t0, 16(sp)
    sd t1, 24(sp)
    ww_req 2
#ifdef AUI_PLATFORM_WLFRAME
8:
#endif
    ld a0, SURF(s0)
    ww_req 6
    ld a0, DISPLAY(s0)
    call wl_display_flush
    bgez a0, 2f
    call __errno_location
    lw t0, 0(a0)
    li t1, 11
    bne t0, t1, .Lw_bad_present
2:
#ifdef AUI_PLATFORM_WLGROUP
    li t0, WG_MAPPED
    add t0, t0, s0
    li t1, 1
    sb t1, 0(t0)
#endif
    li a0, 1
    j 3f
.Lw_bad_present:
    li a0, 0
3:  ww_done
endfunc aui_window_present

function aui_window_action
    ww_save
    beqz s0, .Lw_reject
#ifdef AUI_PLATFORM_WLPOPUP
    li t0, WG_POPUP
    add t0, t0, s0
    lbu t0, 0(t0)
    bnez t0, .Lw_reject
#endif
    ld a0, TOP(s0)
    li t0, 6
    bne a1, t0, 1f
#ifdef AUI_PLATFORM_WAYLAND
    sw a2, GLASS(s0)
    j .Lw_accept
#else
    j .Lw_reject
#endif
1:  li t0, 4
    bltu a1, t0, 2f
    li t1, 5
    bgtu a1, t1, .Lw_reject
    ld t2, SEAT(s0)
    beqz t2, .Lw_reject
    lw t3, SERIAL(s0)
    beqz t3, .Lw_reject
    sd t2, 0(sp)
    sd t3, 8(sp)
    bne a1, t0, 3f
    ww_req 5
    j .Lw_accept
3:  sltiu t0, a2, 11
    beqz t0, .Lw_reject
    li t0, 0x776
    srl t0, t0, a2
    andi t0, t0, 1
    beqz t0, .Lw_reject
    sw a2, 16(sp)
    ww_req 6
    j .Lw_accept
2:  beqz a1, .Lw_reject
    li t0, 1
    bne a1, t0, 4f
    ww_req 13
    j .Lw_accept
4:  li t0, 2
    bne a1, t0, 5f
    ww_req 9
    j .Lw_accept
5:  ww_req 10
.Lw_accept:
    li a0, 1
    j 6f
.Lw_reject:
    li a0, 0
6:  ww_done
endfunc aui_window_action

function aui_window_scale
    beqz a0, 1f
    lw a0, SCALE(a0)
1:  ret
endfunc aui_window_scale

function aui_window_destroy
    ww_save
    beqz s0, 4f
#ifdef AUI_PLATFORM_WLFRAME
    li t0, FRAME_CB
    add t0, t0, s0
    ld a0, 0(t0)
    beqz a0, 8f
    sd zero, 0(t0)
    call wl_proxy_destroy
8:  mv a0, s0
#endif
#ifdef AUI_PLATFORM_WLGROUP
    call aui_group_retire
    beqz a0, 4f
    mv a0, s0
#endif
#ifdef AUI_PLATFORM_WLPARENT
    mv a0, s0
    call aui_parent_dispose
    mv a0, s0
#endif
#ifdef AUI_PLATFORM_WLDECORATION
    mv a0, s0
    call aui_dec_dispose
    mv a0, s0
#endif
#ifdef AUI_PLATFORM_WLDATA
    call aui_data_dispose
    mv a0, s0
#endif
#ifdef AUI_PLATFORM_WLIME
    call aui_ime_dispose
    mv a0, s0
#endif
#ifdef AUI_PLATFORM_WLPAYLOAD
    call aui_packets_clear
    li t0, 4096
    add t0, t0, s0
    ld a0, CURRENT_PACKET-4096(t0)
    call free
#endif
    addi a0, s0, SLOTS
    call .Lw_free_slot
    addi a0, s0, SLOTS+48
    call .Lw_free_slot
#ifdef AUI_PLATFORM_WAYLAND
    addi a0, s0, BLUR
    call aui_wl_dispose
#endif
#ifdef AUI_PLATFORM_WLKEYBOARD
    ld a0, XKB(s0)
    call xkb_state_unref
#endif
    li s1, CUR
1:  add t0, s0, s1
    ld a0, 0(t0)
    beqz a0, 2f
#ifdef AUI_PLATFORM_WLGROUP
    mv a1, s1
    mv a2, s0
    call aui_group_drop
#else
    call wl_proxy_destroy
#endif
2:  addi s1, s1, -8
    bnez s1, 1b
#ifdef AUI_PLATFORM_WLGROUP
    mv a0, s0
    call aui_group_release
#else
    ld a0, DISPLAY(s0)
    beqz a0, 3f
    call wl_display_disconnect
#endif
3:  mv a0, s0
    call free
4:  ww_done
endfunc aui_window_destroy
