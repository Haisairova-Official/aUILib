/* Linux AArch64. One private Wayland display per window. All listeners use
 * the platform C ABI, including the internal aui_queue_event call. */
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

/* 0..47 are six union wl_argument slots. x19 is the window. */
.macro ww_save
    sub sp, sp, 128
    stp x19, x20, [sp, 48]
    stp x21, x22, [sp, 64]
    stp x23, x24, [sp, 80]
    stp x25, x26, [sp, 96]
    str x30, [sp, 112]
    mov x19, x0
.endm
.macro ww_done
    ldp x19, x20, [sp, 48]
    ldp x21, x22, [sp, 64]
    ldp x23, x24, [sp, 80]
    ldp x25, x26, [sp, 96]
    ldr x30, [sp, 112]
    add sp, sp, 128
    ret
.endm
.macro ww_addr reg,sym
    adrp \reg, \sym
    add \reg, \reg, :lo12:\sym
.endm
.macro ww_got sym
    adrp x2, :got:\sym
    ldr x2, [x2, :got_lo12:\sym]
.endm
.macro ww_req op,new=0,drop=0,version=1
    mov w1, \op
.if !\new
    mov x2, xzr
.endif
    mov w3, \version
    mov w4, \drop
    mov x5, sp
    bl wl_proxy_marshal_array_flags
.endm
.macro ww_listen table,data=x19
    ww_addr x1, \table
    mov x2, \data
    bl wl_proxy_add_listener
.endm
.macro ww_make parent,op,iface,dest,fail
    ldr x0, [x19, \parent]
    str xzr, [sp]
    ww_addr x2, \iface
    ww_req \op, 1
    cbz x0, \fail
    str x0, [x19, \dest]
.endm

.text
.p2align 2
.hidden aui_queue_event
function aui_queue_event
    ldp w2, w3, [x0, HEAD]
    add w4, w3, 1
    and w4, w4, 127
    cmp w4, w2
    b.ne 1f
    /* Overflow invalidates the old authorization serials and payloads. */
    str w3, [x0, HEAD]
#ifdef AUI_PLATFORM_WLFRAME
    ldrb w5, [x0, FRAME_QUEUED]
    cbz w5, 8f
    mov w5, 2
    strb w5, [x0, FRAME_QUEUED]
8:
#endif
    str wzr, [x0, SERIAL]
#ifdef AUI_PLATFORM_WLCLIPBOARD
    str wzr, [x0, CLIP_SERIAL]
#endif
#ifdef AUI_PLATFORM_WLREPEAT
    str xzr, [x0, WAIT_BASE]
#endif
#ifdef AUI_PLATFORM_WLPAYLOAD
    stp x0, x30, [sp, -32]!
    stp w3, w4, [sp, 16]
    bl aui_packets_clear
    ldp w3, w4, [sp, 16]
    ldp x0, x30, [sp], 32
#endif
    mov w1, 10
1:  str w4, [x0, TAIL]
    ldp w5, w6, [x0, POS]
    ldr w7, [x0, MODS]
    add x0, x0, QUEUE
    add x0, x0, x3, lsl 5
    stp w1, w5, [x0]
    stp w6, wzr, [x0, 8]
    stp wzr, w7, [x0, 16]
    str xzr, [x0, 24]
    ret
endfunc aui_queue_event

.text
.Lw_global:
    ww_save
    mov x20, x1
    mov w21, w2
    mov x22, x3
    mov w23, w4
#ifdef AUI_PLATFORM_WAYLAND
    add x0, x19, BLUR
    bl aui_wl_global
#endif
#ifdef AUI_PLATFORM_WLDATA
    mov x0, x19
    mov w1, w21
    mov x2, x22
    mov w3, w23
    bl aui_data_global
#endif
#ifdef AUI_PLATFORM_WLIME
    mov x0, x19
    mov w1, w21
    mov x2, x22
    bl aui_ime_global
#endif
#ifdef AUI_PLATFORM_WLPARENT
    mov x0, x19
    mov w1, w21
    mov x2, x22
    bl aui_parent_global
#endif
#ifdef AUI_PLATFORM_WLDECORATION
    mov x0, x19
    mov w1, w21
    mov x2, x22
    bl aui_dec_global
#endif
    ww_addr x24, .Lw_globals
    mov x25, 0
1:  ldr x26, [x24, x25]
    ldr x1, [x26]
    mov x0, x22
    bl strcmp
    cbz w0, 2f
    add x25, x25, 8
    cmp x25, 56
    b.lo 1b
    b 5f
2:  cmp x25, SEAT-COMP
    b.ne 3f
    mov x0, x19
    mov w1, w21
    mov w2, w23
    bl .Lw_bind_seat
    b 5f
3:  add x24, x19, x25
    ldr x0, [x24, COMP]
    cbnz x0, 5f
    ldr x6, [x26]
    stp x21, x6, [sp]
    mov x6, 1
#ifdef AUI_PLATFORM_WLFRAME
    cbnz x25, 8f
    cmp w23, 4
    b.lo 7f
    mov x6, 4
7:  str w6, [x19, FRAME_VER]
8:
#endif
    stp x6, xzr, [sp, 16]
    mov x0, x20
    mov x2, x26
#ifdef AUI_PLATFORM_WLFRAME
    ww_req 0, 1, 0, w6
#else
    ww_req 0, 1
#endif
    str x0, [x24, COMP]
    cbz x0, 5f
    cmp x25, WM-COMP
    b.ne 5f
    ww_listen .Lw_wm
5:  ww_done

.Lw_bind_seat:
    ww_save
    ldr x4, [x19, SEAT]
    cbz x4, 1f
    ldr w4, [x19, SPARE_ID]
    cbnz w4, 9f
    str w1, [x19, SPARE_ID]
    str w2, [x19, SPARE_VERSION]
    b 9f
1:  str w1, [x19, SEAT_ID]
    str w1, [sp]
#ifdef AUI_PLATFORM_WLREPEAT
    mov w20, 4
    cmp w2, w20
    csel w20, w2, w20, lo
    str w20, [x19, SEAT_VERSION]
#else
    mov w20, 1
#endif
    ldr x0, [x19, REG]
    ww_got wl_seat_interface
    ldr x6, [x2]
    str x6, [sp, 8]
    stp x20, xzr, [sp, 16]
    ww_req 0, 1, 0, w20
    str x0, [x19, SEAT]
    cbz x0, 9f
    ww_listen .Lw_seat
#ifdef AUI_PLATFORM_WLDATA
    mov x0, x19
    bl aui_data_attach
#endif
#ifdef AUI_PLATFORM_WLIME
    mov x0, x19
    bl aui_ime_attach
#endif
9:  ww_done

.macro ww_forget off
    ldr x0, [x19, \off]
    str xzr, [x19, \off]
    cbz x0, 8f
.if \off == CUR
    ww_req 0, 0, 1
.else
#ifdef AUI_PLATFORM_WLREPEAT
.if \off == KEYDEV || \off == PTRDEV
    ldr w4, [x19, SEAT_VERSION]
    cmp w4, 3
    b.lo 7f
.if \off == KEYDEV
    ww_req 0, 0, 1
.else
    ww_req 1, 0, 1
.endif
    b 8f
7:
.endif
#endif
    bl wl_proxy_destroy
.endif
8:
.endm

.Lw_remove:
    ww_save
    mov w20, w2
#ifdef AUI_PLATFORM_WAYLAND
    add x0, x19, BLUR
    mov w1, w20
    bl aui_wl_remove
#endif
#ifdef AUI_PLATFORM_WLDATA
    mov x0, x19
    mov w1, w20
    bl aui_data_remove
#endif
#ifdef AUI_PLATFORM_WLIME
    mov x0, x19
    mov w1, w20
    bl aui_ime_remove
#endif
#ifdef AUI_PLATFORM_WLPARENT
    mov x0, x19
    mov w1, w20
    bl aui_parent_remove
#endif
#ifdef AUI_PLATFORM_WLDECORATION
    mov x0, x19
    mov w1, w20
    bl aui_dec_remove
#endif
    ldr w3, [x19, SPARE_ID]
    cmp w3, w20
    b.ne 1f
    str wzr, [x19, SPARE_ID]
1:  ldr w3, [x19, SEAT_ID]
    cmp w3, w20
    b.ne 9f
    str wzr, [x19, SEAT_ID]
    mov x0, x19
    mov w2, 0
    bl .Lw_caps
    ww_forget SEAT
    mov x0, x19
    mov w1, 10
    bl aui_queue_event
    ldr w1, [x19, SPARE_ID]
    cbz w1, 9f
    str wzr, [x19, SPARE_ID]
    ldr w2, [x19, SPARE_VERSION]
    mov x0, x19
    bl .Lw_bind_seat
9:  ww_done

.Lw_ping:
    str x30, [sp, -16]!
    str w2, [sp, 8]
    mov x0, x1
    mov w1, 3
    mov x2, xzr
    mov w3, 1
    mov w4, 0
    add x5, sp, 8
    bl wl_proxy_marshal_array_flags
    ldr x30, [sp], 16
    ret
.Lw_size:
#ifdef AUI_PLATFORM_WLDECORATION
    b aui_dec_toplevel
#else
    cmp w2, 0
    b.le 1f
    str w2, [x0, WIDTH]
1:  cmp w3, 0
    b.le .Lw_noop
    str w3, [x0, HEIGHT]
#endif
.Lw_noop:
    ret
.Lw_close:
    mov w1, 1
    str w1, [x0, CLOSED]
    ret
.Lw_configure:
    stp x0, x30, [sp, -32]!
    str w2, [sp, 16]
    mov x0, x1
    mov w1, 4
    mov x2, xzr
    mov w3, 1
    mov w4, 0
    add x5, sp, 16
    bl wl_proxy_marshal_array_flags
    ldp x0, x30, [sp], 32
    mov w1, 1
#ifdef AUI_PLATFORM_WLDECORATION
    ldr w2, [x0, D_PENDING]
    str w2, [x0, D_APPLIED]
#endif
    str w1, [x0, CONFIG]
    b aui_queue_event
.Lw_scale:
    sub w3, w2, 1
    cmp w3, 959
    b.hi .Lw_noop
    str w2, [x0, SCALE]
#ifdef AUI_PLATFORM_WLIME
    stp x0, x30, [sp, -16]!
    bl aui_ime_rescale
    ldp x0, x30, [sp], 16
#endif
    ldr w1, [x0, CONFIG]
    cbz w1, .Lw_noop
    mov w1, 1
    b aui_queue_event

.Lw_caps:
    ww_save
    mov w20, w2
    tbnz w20, 0, .Lw_has_pointer
    str wzr, [x19, SERIAL]
    ww_forget CUR
    ww_forget PTRDEV
#ifdef AUI_PLATFORM_WLGROUP
    mov x6, WG_PTR
    strb wzr, [x19, x6]
#endif
    b 1f
.Lw_has_pointer:
    ldr x0, [x19, PTRDEV]
    cbnz x0, 1f
    ldr x0, [x19, SEAT]
    str xzr, [sp]
    ww_got wl_pointer_interface
#ifdef AUI_PLATFORM_WLREPEAT
    ldr w21, [x19, SEAT_VERSION]
    ww_req 0, 1, 0, w21
#else
    ww_req 0, 1
#endif
    cbz x0, 1f
    str x0, [x19, PTRDEV]
    ww_listen .Lw_pointer
    ldr x0, [x19, CURM]
    cbz x0, 1f
    ldr x6, [x19, PTRDEV]
    str x6, [sp, 8]
    ww_make CURM, 1, .Lwp_cursor_shape_device_v1, CUR, 1f
1:
#if defined(AUI_PLATFORM_WLKEYBOARD) || defined(AUI_PLATFORM_WLCLIPBOARD)
    tbnz w20, 1, .Lw_has_keyboard
    ldr x0, [x19, KEYDEV]
    cbz x0, 2f
    ww_forget KEYDEV
#ifdef AUI_PLATFORM_WLGROUP
    mov x6, WG_KEY
    strb wzr, [x19, x6]
#endif
#ifdef AUI_PLATFORM_WLCLIPBOARD
    mov x0, x19
    bl aui_clip_blur
#endif
#ifdef AUI_PLATFORM_WLKEYBOARD
    ldr x0, [x19, XKB]
    str xzr, [x19, XKB]
    bl xkb_state_unref
    str wzr, [x19, MODS]
#ifdef AUI_PLATFORM_WLREPEAT
    str xzr, [x19, WAIT_BASE]
    str wzr, [x19, R_RATE]
#endif
    mov x0, x19
    mov w1, 7
    bl aui_queue_event
#endif
    b 2f
.Lw_has_keyboard:
    ldr x0, [x19, KEYDEV]
    cbnz x0, 2f
    ldr x0, [x19, SEAT]
    str xzr, [sp]
    ww_got wl_keyboard_interface
#ifdef AUI_PLATFORM_WLREPEAT
    ldr w21, [x19, SEAT_VERSION]
    ww_req 1, 1, 0, w21
#else
    ww_req 1, 1
#endif
    cbz x0, 2f
    str x0, [x19, KEYDEV]
#ifdef AUI_PLATFORM_WLKEYBOARD
    ww_listen aui_key_listener
#else
    ww_listen aui_clip_listener
#endif
#endif
2:  ww_done

.Lw_enter:
#ifdef AUI_PLATFORM_WLGROUP
    ldr x6, [x0, SURF]
    cmp x3, x6
    cset w6, eq
    mov x7, WG_PTR
    strb w6, [x0, x7]
    b.ne .Lw_noop
#endif
    ww_save
    mov w20, w4
    mov w21, w5
    ldr x0, [x19, CUR]
    cbz x0, 1f
    str w2, [sp]
    mov w6, 1
    str w6, [sp, 8]
    ww_req 1
1:  mov x0, x19
    mov w3, w20
    mov w4, w21
    bl .Lw_motion
    ww_done
.Lw_motion:
#ifdef AUI_PLATFORM_WLGROUP
    mov x6, WG_PTR
    ldrb w6, [x0, x6]
    cbz w6, .Lw_noop
#endif
    ldr w5, [x0, SCALE]
    smull x3, w3, w5
    smull x4, w4, w5
    mov x6, 30720
    sdiv x3, x3, x6
    sdiv x4, x4, x6
    stp w3, w4, [x0, POS]
    mov w1, 3
    b aui_queue_event
.Lw_leave:
#ifdef AUI_PLATFORM_WLGROUP
    ldr x6, [x0, SURF]
    cmp x3, x6
    b.ne .Lw_noop
    mov x6, WG_PTR
    strb wzr, [x0, x6]
#endif
    str wzr, [x0, SERIAL]
    mov w1, 8
    b aui_queue_event
.Lw_button:
#ifdef AUI_PLATFORM_WLGROUP
    mov x6, WG_PTR
    ldrb w6, [x0, x6]
    cbz w6, .Lw_noop
#endif
    str wzr, [x0, SERIAL]
    cbz w5, 1f
    str w2, [x0, SERIAL]
#ifdef AUI_PLATFORM_WLCLIPBOARD
    str w2, [x0, CLIP_SERIAL]
#endif
1:  str x30, [sp, -32]!
    stp w4, w5, [sp, 8]
    str w2, [sp, 16]
    mov w1, 4
    bl aui_queue_event
    ldp w4, w5, [sp, 8]
    ldr w2, [sp, 16]
    ldr x30, [sp], 32
    str w2, [x0, 28]
    stp w5, w4, [x0, 12]
    ret
.Lw_axis:
#ifdef AUI_PLATFORM_WLGROUP
    mov x6, WG_PTR
    ldrb w6, [x0, x6]
    cbz w6, .Lw_noop
#endif
    str x30, [sp, -16]!
    stp w3, w4, [sp, 8]
    mov w1, 5
    bl aui_queue_event
    ldp w3, w4, [sp, 8]
    ldr x30, [sp], 16
    stp w4, w3, [x0, 12]
    ret

#ifdef AUI_PLATFORM_WLGROUP
function aui_window_create
    mov x4, xzr
    mov x5, xzr
    b aui_group_create
endfunc aui_window_create
.hidden aui_group_create
#define WIN_CREATE aui_group_create
#else
#define WIN_CREATE aui_window_create
#endif
function WIN_CREATE
    ww_save
#ifdef AUI_PLATFORM_WLGROUP
    mov x24, x4
    mov x25, x5
#endif
    mov x20, x0
    mov x21, x1
    mov w22, w2
    mov w23, w3
    sub w4, w2, 1
    sub w5, w3, 1
    orr w4, w4, w5
    cmp w4, 16384
    b.hs .Lw_null
    mov w0, 1
    mov w1, WINDOW_BYTES
    bl calloc
    cbz x0, .Lw_null
    mov x19, x0
    stp w22, w23, [x19, WIDTH]
    mov w6, 120
    str w6, [x19, SCALE]
#ifdef AUI_PLATFORM_WLGROUP
    mov x1, x24
    mov x2, x25
    bl aui_group_connect
#else
    mov x0, xzr
    bl wl_display_connect
#endif
    cbz x0, .Lw_failed
    str x0, [x19, DISPLAY]
    ww_got wl_registry_interface
    str xzr, [sp]
    ww_req 1, 1
    cbz x0, .Lw_failed
    str x0, [x19, REG]
    ww_listen .Lw_registry
    ldr x0, [x19, DISPLAY]
    bl wl_display_roundtrip
    tbnz w0, 31, .Lw_failed
    ldr x0, [x19, WM]
    cbz x0, .Lw_failed
    ldr x0, [x19, SHM]
    cbz x0, .Lw_failed
    ldr x0, [x19, COMP]
    cbz x0, .Lw_failed
    ww_got wl_surface_interface
    str xzr, [sp]
#ifdef AUI_PLATFORM_WLFRAME
    ldr w6, [x19, FRAME_VER]
    ww_req 0, 1, 0, w6
#else
    ww_req 0, 1
#endif
    cbz x0, .Lw_failed
    str x0, [x19, SURF]
    str x0, [sp, 8]
    ww_make WM, 2, .Lxdg_surface, XDG, .Lw_failed
    ww_listen .Lw_xdg
#ifdef AUI_PLATFORM_WLPOPUP
    cbz x25, .Lw_top_create
    mov x0, x19
    mov x1, x25
    bl aui_popup_setup
    cbz w0, .Lw_failed
    b .Lw_role_ready
.Lw_top_create:
#endif
    ww_make XDG, 1, .Lxdg_toplevel, TOP, .Lw_failed
    ww_listen .Lw_top
#ifdef AUI_PLATFORM_WLDECORATION
    mov x0, x19
    bl aui_dec_attach
    cbz w0, .Lw_failed
#endif
#ifdef AUI_PLATFORM_WLGROUP
    cbz x24, .Lw_title
    ldr x6, [x24, TOP]
    str x6, [sp]
    ldr x0, [x19, TOP]
    ww_req 1
.Lw_title:
#endif
    ww_addr x6, .Lw_name
    cmp x20, 0
    csel x20, x20, x6, ne
    cmp x21, 0
    csel x21, x21, x6, ne
    str x20, [sp]
    ldr x0, [x19, TOP]
    ww_req 2
    str x21, [sp]
    ldr x0, [x19, TOP]
    ww_req 3
.Lw_role_ready:
    ldr x0, [x19, VP]
    cbz x0, 1f
    ldr x0, [x19, SCALEM]
    cbz x0, 1f
    ldr x6, [x19, SURF]
    str x6, [sp, 8]
    ww_make VP, 1, .Lwp_viewport, VIEW, .Lw_failed
    ww_make SCALEM, 1, .Lwp_fractional_scale_v1, FRAC, .Lw_failed
    ww_listen .Lw_scaleListener
1:  ldr x0, [x19, SURF]
    ww_req 6
    ldr x0, [x19, DISPLAY]
    bl wl_display_roundtrip
    tbnz w0, 31, .Lw_failed
    mov x0, x19
    b 2f
.Lw_failed:
    mov x0, x19
    bl aui_window_destroy
.Lw_null:
    mov x0, xzr
2:  ww_done
endfunc WIN_CREATE

function aui_window_poll
    ww_save
    mov x20, x1
    mov w21, w2
    cbz x19, .Lw_lost
    cbz x20, .Lw_lost
#ifdef AUI_PLATFORM_WLPAYLOAD
    ldr x0, [x19, CURRENT_PACKET]
    str xzr, [x19, CURRENT_PACKET]
    bl free
#endif
    ldr x0, [x19, DISPLAY]
    bl wl_display_dispatch_pending
    tbnz w0, 31, .Lw_lost
#ifdef AUI_HAS_WAIT
    ldp w2, w3, [x19, HEAD]
    ldr w4, [x19, CLOSED]
    cmp w2, w3
    ccmp w4, 0, 0, eq
    csel w1, w21, wzr, eq
    mov x0, x19
    bl aui_wait_once
    tbnz w0, 31, .Lw_lost
#else
    mov w22, 0
#endif
.Lw_pop:
    ldr w2, [x19, CLOSED]
    cbnz w2, .Lw_closing
    ldp w2, w3, [x19, HEAD]
    cmp w2, w3
    b.ne .Lw_deliver
#ifdef AUI_HAS_WAIT
    b .Lw_timeout
#else
    cbnz w22, .Lw_timeout
    mov w22, 1
    ldr x0, [x19, DISPLAY]
    bl wl_display_get_fd
    stp w0, w22, [sp]
    ldr x0, [x19, DISPLAY]
    bl wl_display_flush
    tbz w0, 31, 1f
    bl __errno_location
    ldr w3, [x0]
    cmp w3, 11
    b.ne .Lw_lost
    mov w3, 5
    str w3, [sp, 4]
1:  mov x0, sp
    mov w1, 1
    mov w2, w21
    bl poll
    cbz w0, .Lw_timeout
    tbnz w0, 31, .Lw_interrupt
    ldrh w3, [sp, 6]
    ldr x0, [x19, DISPLAY]
    tbnz w3, 0, 2f
    tbz w3, 2, .Lw_lost
    bl wl_display_flush
    b .Lw_timeout
2:  bl wl_display_dispatch
    tbnz w0, 31, .Lw_lost
    b .Lw_pop
.Lw_interrupt:
    bl __errno_location
    ldr w3, [x0]
    cmp w3, 4
    b.ne .Lw_lost
    b .Lw_timeout
#endif
.Lw_closing:
    mov x2, 2
    stp x2, xzr, [x20]
    stp xzr, xzr, [x20, 16]
    b .Lw_got
.Lw_deliver:
#ifdef AUI_PLATFORM_WLFRAME
    ldrb w6, [x19, FRAME_QUEUED]
    cmp w6, 2
    b.ne 8f
    mov x3, 21
    ldr w4, [x19, FRAME_TIME]
    stp x3, xzr, [x20]
    stp x4, xzr, [x20, 16]
    b .Lw_frame_delivered
8:
#endif
#ifdef AUI_PLATFORM_WLPAYLOAD
    add x3, x19, x2, lsl 3
    ldr x4, [x3, PAYLOADS]
    str xzr, [x3, PAYLOADS]
    str x4, [x19, CURRENT_PACKET]
#endif
    add w3, w2, 1
    and w3, w3, 127
    str w3, [x19, HEAD]
    add x2, x19, x2, lsl 5
    ldp x3, x4, [x2, QUEUE]
    ldp x5, x6, [x2, QUEUE+16]
    stp x3, x4, [x20]
    stp x5, x6, [x20, 16]
#ifdef AUI_PLATFORM_WLFRAME
    cmp w3, 21
    b.ne .Lw_got
.Lw_frame_delivered:
    strb wzr, [x19, FRAME_QUEUED]
#endif
.Lw_got:
    mov w0, 1
    b .Lw_polled
.Lw_lost:
    mov w0, -1
    b .Lw_polled
.Lw_timeout:
    mov w0, 0
.Lw_polled:
    ww_done
endfunc aui_window_poll

.text
.Lw_release:
    str wzr, [x0, 24]
    ldr x0, [x0, 40]
    ldr w1, [x0, WAITING]
    cbz w1, .Lw_noop
    str wzr, [x0, WAITING]
    mov w1, 9
    b aui_queue_event
.Lw_free_slot:
    ww_save
    ldr x0, [x19]
    cbz x0, 1f
    ww_req 0, 0, 1
    str xzr, [x19]
1:  ldp x0, x1, [x19, 8]
    cbz x0, 2f
    bl munmap
    str xzr, [x19, 8]
2:  ww_done

.macro ww_dim off,reg
    ldr w6, [x19, \off]
    sub w7, w6, 1
    cmp w7, 16384
    b.hs .Lw_begin_fail
    mul w6, w6, w8
    add w6, w6, 60
    udiv \reg, w6, w9
    sub w7, \reg, 1
    cmp w7, 16384
    b.hs .Lw_begin_fail
.endm
function aui_window_begin
    ww_save
    mov x20, x1
    cbz x19, .Lw_begin_fail
    cbz x20, .Lw_begin_fail
    ldr x6, [x19, ACTIVE]
    cbnz x6, .Lw_begin_fail
    ldr w6, [x19, CONFIG]
    cbz w6, .Lw_wait
#ifdef AUI_PLATFORM_WLDECORATION
    ldr x6, [x19, D_PROTO]
    cbz x6, 7f
    ldr w6, [x19, D_APPLIED]
    tst w6, 3
    b.eq .Lw_wait
7:
#endif
    add x21, x19, SLOTS
#ifdef AUI_PLATFORM_WLFRAME
    ldrb w6, [x19, FRAME_NEXT]
    cbz w6, 8f
    ldr w6, [x21, 48+24]
    cbnz w6, 8f
    add x21, x21, 48
    b 1f
8:
#endif
    ldr w6, [x21, 24]
    cbz w6, 1f
    add x21, x21, 48
    ldr w6, [x21, 24]
    cbz w6, 1f
    mov w6, 1
    str w6, [x19, WAITING]
.Lw_wait:
    mov w0, 0
    b .Lw_begun
1:  ldr w8, [x19, SCALE]
    mov w9, 120
    ww_dim WIDTH, w22
    ww_dim HEIGHT, w23
    ldr x6, [x21]
    cbz x6, 2f
    ldp w6, w7, [x21, 28]
    cmp w6, w22
    ccmp w7, w23, 0, eq
    b.eq .Lw_reuse
2:  mov x0, x21
    bl .Lw_free_slot
    stp w22, w23, [x21, 28]
    str x19, [x21, 40]
    mul w6, w22, w23
    lsl x6, x6, 2
    str x6, [x21, 16]
    ww_addr x0, .Lw_name
    mov w1, 1
    bl memfd_create
    tbnz w0, 31, .Lw_begin_fail
    mov w24, w0
    ldr x1, [x21, 16]
    bl ftruncate
    cbnz w0, .Lw_fd_fail
    mov x0, xzr
    ldr x1, [x21, 16]
    mov w2, 3
    mov w3, 1
    mov w4, w24
    mov x5, xzr
    bl mmap
    cmn x0, 1
    b.eq .Lw_fd_fail
    str x0, [x21, 8]
    ldr x0, [x19, SHM]
    stp xzr, x24, [sp]
    ldr x6, [x21, 16]
    str x6, [sp, 16]
    ww_got wl_shm_pool_interface
    ww_req 0, 1
    mov x25, x0
    mov w0, w24
    bl close
    cbz x25, .Lw_begin_fail
    mov x0, x25
    stp xzr, xzr, [sp]
    stp x22, x23, [sp, 16]
    lsl x6, x22, 2
    stp x6, xzr, [sp, 32]
    ww_got wl_buffer_interface
    ww_req 0, 1
    str x0, [x21]
    mov x0, x25
    ww_req 1, 0, 1
    ldr x0, [x21]
    cbz x0, .Lw_begin_fail
    ww_listen .Lw_buffer, x21
.Lw_reuse:
    str x21, [x19, ACTIVE]
#ifdef AUI_PLATFORM_WLFRAME
    add x6, x19, SLOTS
    cmp x21, x6
    cset w6, eq
    strb w6, [x19, FRAME_NEXT]
#endif
    ldr x6, [x21, 8]
    str x6, [x20]
    stp w22, w23, [x20, 8]
    str w22, [x20, 16]
    mov w0, 1
    b .Lw_begun
.Lw_fd_fail:
    mov w0, w24
    bl close
.Lw_begin_fail:
    mov w0, -1
.Lw_begun:
    ww_done
endfunc aui_window_begin

function aui_window_present
    ww_save
    cbz x19, .Lw_bad_present
    ldr x20, [x19, ACTIVE]
    cbz x20, .Lw_bad_present
    str xzr, [x19, ACTIVE]
    mov w6, 1
    str w6, [x20, 24]
    ldr x0, [x19, VIEW]
    cbz x0, 1f
    ldp w6, w7, [x19, WIDTH]
    stp x6, x7, [sp]
    ww_req 2
1:
#ifdef AUI_PLATFORM_WAYLAND
    add x0, x19, BLUR
    ldr x1, [x19, COMP]
    ldr x2, [x19, SURF]
    ldp w3, w4, [x19, WIDTH]
    ldr w5, [x19, GLASS]
    bl aui_wl_apply
#endif
    ldr x0, [x19, SURF]
    ldr x6, [x20]
    stp x6, xzr, [sp]
    str xzr, [sp, 16]
    ww_req 1
#ifdef AUI_PLATFORM_WLFRAME
    ldrb w6, [x19, FRAME_SENT]
    strb wzr, [x19, FRAME_SENT]
    cbnz w6, 8f
#endif
    ldr x0, [x19, SURF]
    stp xzr, xzr, [sp]
    ldp w6, w7, [x19, WIDTH]
    stp x6, x7, [sp, 16]
    ww_req 2
#ifdef AUI_PLATFORM_WLFRAME
8:
#endif
    ldr x0, [x19, SURF]
    ww_req 6
    ldr x0, [x19, DISPLAY]
    bl wl_display_flush
    tbz w0, 31, 2f
    bl __errno_location
    ldr w6, [x0]
    cmp w6, 11
    b.ne .Lw_bad_present
2:
#ifdef AUI_PLATFORM_WLGROUP
    mov x6, WG_MAPPED
    mov w7, 1
    strb w7, [x19, x6]
#endif
    mov w0, 1
    b 3f
.Lw_bad_present:
    mov w0, 0
3:  ww_done
endfunc aui_window_present

function aui_window_action
    ww_save
    cbz x19, .Lw_reject
#ifdef AUI_PLATFORM_WLPOPUP
    mov x6, WG_POPUP
    ldrb w6, [x19, x6]
    cbnz w6, .Lw_reject
#endif
    ldr x0, [x19, TOP]
    cmp w1, 6
    b.ne 1f
#ifdef AUI_PLATFORM_WAYLAND
    str w2, [x19, GLASS]
    b .Lw_accept
#else
    b .Lw_reject
#endif
1:  cmp w1, 4
    b.lo 2f
    cmp w1, 5
    b.hi .Lw_reject
    ldr x6, [x19, SEAT]
    cbz x6, .Lw_reject
    ldr w7, [x19, SERIAL]
    cbz w7, .Lw_reject
    stp x6, x7, [sp]
    cmp w1, 4
    b.ne 3f
    ww_req 5
    b .Lw_accept
3:  cmp w2, 10
    b.hi .Lw_reject
    mov w6, 0x776
    lsr w6, w6, w2
    tbz w6, 0, .Lw_reject
    str w2, [sp, 16]
    ww_req 6
    b .Lw_accept
2:  cbz w1, .Lw_reject
    cmp w1, 1
    b.ne 4f
    ww_req 13
    b .Lw_accept
4:  cmp w1, 2
    b.ne 5f
    ww_req 9
    b .Lw_accept
5:  ww_req 10
.Lw_accept:
    mov w0, 1
    b 6f
.Lw_reject:
    mov w0, 0
6:  ww_done
endfunc aui_window_action

function aui_window_scale
    cbz x0, 1f
    ldr w0, [x0, SCALE]
1:  ret
endfunc aui_window_scale

function aui_window_destroy
    ww_save
    cbz x19, 4f
#ifdef AUI_PLATFORM_WLFRAME
    ldr x0, [x19, FRAME_CB]
    cbz x0, 8f
    str xzr, [x19, FRAME_CB]
    bl wl_proxy_destroy
8:  mov x0, x19
#endif
#ifdef AUI_PLATFORM_WLGROUP
    bl aui_group_retire
    cbz w0, 4f
    mov x0, x19
#endif
#ifdef AUI_PLATFORM_WLPARENT
    mov x0, x19
    bl aui_parent_dispose
    mov x0, x19
#endif
#ifdef AUI_PLATFORM_WLDECORATION
    mov x0, x19
    bl aui_dec_dispose
    mov x0, x19
#endif
#ifdef AUI_PLATFORM_WLDATA
    bl aui_data_dispose
    mov x0, x19
#endif
#ifdef AUI_PLATFORM_WLIME
    bl aui_ime_dispose
    mov x0, x19
#endif
#ifdef AUI_PLATFORM_WLPAYLOAD
    bl aui_packets_clear
    ldr x0, [x19, CURRENT_PACKET]
    bl free
#endif
    add x0, x19, SLOTS
    bl .Lw_free_slot
    add x0, x19, SLOTS+48
    bl .Lw_free_slot
#ifdef AUI_PLATFORM_WAYLAND
    add x0, x19, BLUR
    bl aui_wl_dispose
#endif
#ifdef AUI_PLATFORM_WLKEYBOARD
    ldr x0, [x19, XKB]
    bl xkb_state_unref
#endif
    mov x20, CUR
1:  ldr x0, [x19, x20]
    cbz x0, 2f
#ifdef AUI_PLATFORM_WLGROUP
    mov x1, x20
    mov x2, x19
    bl aui_group_drop
#else
    bl wl_proxy_destroy
#endif
2:  subs x20, x20, 8
    b.ne 1b
#ifdef AUI_PLATFORM_WLGROUP
    mov x0, x19
    bl aui_group_release
#else
    ldr x0, [x19, DISPLAY]
    cbz x0, 3f
    bl wl_display_disconnect
#endif
3:  mov x0, x19
    bl free
4:  ww_done
endfunc aui_window_destroy
