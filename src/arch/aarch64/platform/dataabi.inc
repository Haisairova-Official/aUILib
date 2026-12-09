/* The low 48 bytes hold union wl_argument slots, pipe fds or signal masks.
 * x19 is listener data. All arguments and scratch registers are volatile. */
#include "../abi.inc"
#include "../../../platform/wlstate.inc"
.macro data_save
    sub sp, sp, 112
    stp x19, x20, [sp, 48]
    stp x21, x22, [sp, 64]
    stp x23, x24, [sp, 80]
    stp x25, x30, [sp, 96]
    mov x19, x0
.endm
.macro data_done
    ldp x19, x20, [sp, 48]
    ldp x21, x22, [sp, 64]
    ldp x23, x24, [sp, 80]
    ldp x25, x30, [sp, 96]
    add sp, sp, 112
    ret
.endm
.macro data_addr reg,label
    adrp \reg, \label
    add \reg, \reg, :lo12:\label
.endm
.macro data_got name
    adrp x2, :got:\name
    ldr x2, [x2, :got_lo12:\name]
.endm
.macro data_req op,new=0,drop=0
    mov w1, \op
.if !\new
    mov x2, xzr
    mov w3, 1
.endif
    mov w4, \drop
    mov x5, sp
    bl wl_proxy_marshal_array_flags
.endm
.macro data_listen table,data=x19
    data_addr x1, \table
    mov x2, \data
    bl wl_proxy_add_listener
.endm
.text
