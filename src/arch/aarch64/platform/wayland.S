/* Optional EXT and KDE background blur. All v1 requests use the Wayland
 * variadic ABI. Ninth argument is passed at sp, before saved registers. */
#include "../abi.inc"
#include "../../../platform/wayland.inc"
.macro enter name
    function \name
    sub sp, sp, 80
    stp x19, x20, [sp, 16]
    stp x21, x22, [sp, 32]
    stp x23, x24, [sp, 48]
    str x30, [sp, 64]
    mov x19, x0
.endm
.macro leave name
    ldp x19, x20, [sp, 16]
    ldp x21, x22, [sp, 32]
    ldp x23, x24, [sp, 48]
    ldr x30, [sp, 64]
    add sp, sp, 80
    ret
    endfunc \name
.endm
.macro address reg,sym
    adrp \reg, \sym
    add \reg, \reg, :lo12:\sym
.endm
.macro req op,drop=0
    mov w1, \op
    mov x2, 0
    mov w3, 1
    mov w4, \drop
    bl wl_proxy_marshal_flags
.endm

enter aui_wl_clear
    cbz x19, 3f
    ldr x0, [x19, EFFECT]
    cbz x0, 3f
    ldr w8, [x19, PROVIDER]
    cmp w8, 2
    b.ne 1f
    ldr x0, [x19, KDE]
    ldr x5, [x19, SURFACE]
    req 1
    ldr x0, [x19, EFFECT]
    req 2, 1
    b 2f
1:  req 0, 1
2:  stp xzr, xzr, [x19, EFFECT]
    str wzr, [x19, PROVIDER]
    str xzr, [x19, WIDTH]
3:  leave aui_wl_clear

function aui_wl_capabilities
    cbz x0, 1f
    ldr x8, [x0, EXT]
    cmp x8, x1
    b.ne 1f
    str w2, [x0, CAPS]
    tbnz w2, 0, 1f
    ldr w8, [x0, PROVIDER]
    cmp w8, 1
    b.eq aui_wl_clear
1:  ret
endfunc aui_wl_capabilities

.macro match manager,offset,other
    ldr x8, [x19, \offset]
    cbnz x8, \other
    address x2, \manager
    ldr x6, [x2]
    mov x8, x6
    mov x9, x3
1:  ldrb w10, [x8], 1
    ldrb w11, [x9], 1
    cmp w10, w11
    b.ne \other
    cbnz w10, 1b
    mov x21, \offset
    b .Lbind
.endm
enter aui_wl_global
    cbz x19, .Lglobal_done
    cbz x1, .Lglobal_done
    cbz x3, .Lglobal_done
    cbz w4, .Lglobal_done
    mov w20, w2
    mov x0, x1
    match .Lext_manager, EXT, .Lkde
.Lkde:
    match .Lkde_manager, KDE, .Lglobal_done
.Lbind:
    mov w1, 0
    mov w3, 1
    mov w4, 0
    mov w5, w20
    mov w7, 1
    str xzr, [sp]
    bl wl_proxy_marshal_flags
    cbz x0, .Lglobal_done
    str x0, [x19, x21]
    cbz x21, 2f
    str w20, [x19, KDE_ID]
    b .Lglobal_done
2:  address x1, .Llistener
    mov x2, x19
    bl wl_proxy_add_listener
    cbnz w0, 3f
    str w20, [x19, EXT_ID]
    b .Lglobal_done
3:  ldr x0, [x19, EXT]
    req 0, 1
    str xzr, [x19, EXT]
.Lglobal_done:
    leave aui_wl_global

enter aui_wl_remove
    cbz x19, 4f
    mov w20, w1
    ldr x8, [x19, EXT]
    cbz x8, 2f
    ldr w8, [x19, EXT_ID]
    cmp w8, w20
    b.ne 2f
    ldr w8, [x19, PROVIDER]
    cmp w8, 1
    b.ne 1f
    bl aui_wl_clear
1:  ldr x0, [x19, EXT]
    req 0, 1
    str xzr, [x19, EXT]
    str wzr, [x19, EXT_ID]
    str wzr, [x19, CAPS]
2:  ldr x8, [x19, KDE]
    cbz x8, 4f
    ldr w8, [x19, KDE_ID]
    cmp w8, w20
    b.ne 4f
    ldr w8, [x19, PROVIDER]
    cmp w8, 2
    b.ne 3f
    mov x0, x19
    bl aui_wl_clear
3:  ldr x0, [x19, KDE]
    bl wl_proxy_destroy
    str xzr, [x19, KDE]
    str wzr, [x19, KDE_ID]
4:  leave aui_wl_remove

function aui_wl_available
    cbz x0, 2f
    ldr x8, [x0, EXT]
    cbz x8, 1f
    ldr w8, [x0, CAPS]
    tbz w8, 0, 1f
    mov w0, 1
    ret
1:  ldr x8, [x0, KDE]
    cmp x8, 0
    cset w0, ne
    lsl w0, w0, 1
2:  ret
endfunc aui_wl_available

enter aui_wl_apply
    cbz x19, .Lfail
    cbz w5, .Ldisable
    cbz x1, .Ldisable
    cbz x2, .Ldisable
    cmp w3, 0
    b.le .Ldisable
    cmp w4, 0
    b.le .Ldisable
    mov x20, x1
    mov x21, x2
    mov w22, w3
    mov w23, w4
    bl aui_wl_available
    cbz w0, .Ldisable
    mov w24, w0
    ldr w8, [x19, PROVIDER]
    cmp w8, w24
    b.ne .Lreplace
    ldr x8, [x19, SURFACE]
    cmp x8, x21
    b.ne .Lreplace
    ldr x8, [x19, EFFECT]
    cbz x8, .Lregion
    ldp w8, w9, [x19, WIDTH]
    cmp w8, w22
    ccmp w9, w23, 0, eq
    b.eq .Lsuccess
    b .Lregion
.Lreplace:
    mov x0, x19
    bl aui_wl_clear
.Lregion:
    mov x0, x20
    bl wl_proxy_get_version
    mov w3, w0
    mov x0, x20
    mov w1, 1
    adrp x2, :got:wl_region_interface
    ldr x2, [x2, :got_lo12:wl_region_interface]
    mov w4, 0
    mov x5, 0
    bl wl_proxy_marshal_flags
    cbz x0, .Ldisable
    mov x20, x0
    ldr x8, [x19, EFFECT]
    cbnz x8, .Ladd
    ldr x0, [x19, EXT]
    address x2, .Lext_surface
    mov w1, 1
    cmp w24, 1
    b.eq 1f
    ldr x0, [x19, KDE]
    address x2, .Lkde_surface
    mov w1, 0
1:  mov w3, 1
    mov w4, 0
    mov x5, 0
    mov x6, x21
    bl wl_proxy_marshal_flags
    cbz x0, .Lrelease
    stp x0, x21, [x19, EFFECT]
    str w24, [x19, PROVIDER]
.Ladd:
    mov x0, x20
    bl wl_proxy_get_version
    mov w3, w0
    mov x0, x20
    mov w1, 1
    mov x2, 0
    mov w4, 0
    mov w5, 0
    mov w6, 0
    mov w7, w22
    str x23, [sp]
    bl wl_proxy_marshal_flags
    ldr x0, [x19, EFFECT]
    mov x5, x20
    req 1
    cmp w24, 2
    b.ne 2f
    ldr x0, [x19, EFFECT]
    req 0
2:  stp w22, w23, [x19, WIDTH]
.Lrelease:
    mov x0, x20
    bl wl_proxy_get_version
    mov w3, w0
    mov x0, x20
    mov w1, 0
    mov x2, 0
    mov w4, 1
    bl wl_proxy_marshal_flags
    ldr x8, [x19, EFFECT]
    cbz x8, .Lfail
.Lsuccess:
    mov w0, 1
    b .Lresult
.Ldisable:
    mov x0, x19
    bl aui_wl_clear
.Lfail:
    mov w0, 0
.Lresult:
    leave aui_wl_apply

enter aui_wl_dispose
    cbz x19, 1f
    bl aui_wl_clear
    mov x0, x19
    ldr w1, [x19, EXT_ID]
    bl aui_wl_remove
    mov x0, x19
    ldr w1, [x19, KDE_ID]
    bl aui_wl_remove
1:  leave aui_wl_dispose
