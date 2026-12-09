/* RV64 LP64D. The fourth variadic argument is passed at 0(sp).
 * No generated protocol stubs or shared runtime state. */
#include "../abi.inc"
#include "../../../platform/wayland.inc"
.macro enter name
    function \name
    addi sp, sp, -64
    sd s0, 8(sp)
    sd s1, 16(sp)
    sd s2, 24(sp)
    sd s3, 32(sp)
    sd s4, 40(sp)
    sd s5, 48(sp)
    sd ra, 56(sp)
    mv s0, a0
.endm
.macro leave name
    ld s0, 8(sp)
    ld s1, 16(sp)
    ld s2, 24(sp)
    ld s3, 32(sp)
    ld s4, 40(sp)
    ld s5, 48(sp)
    ld ra, 56(sp)
    addi sp, sp, 64
    ret
    endfunc \name
.endm
.macro req op,drop=0
    li a1, \op
    li a2, 0
    li a3, 1
    li a4, \drop
    call wl_proxy_marshal_flags
.endm

enter aui_wl_clear
    beqz s0, 3f
    ld a0, EFFECT(s0)
    beqz a0, 3f
    lw t0, PROVIDER(s0)
    li t1, 2
    bne t0, t1, 1f
    ld a0, KDE(s0)
    ld a5, SURFACE(s0)
    req 1
    ld a0, EFFECT(s0)
    req 2, 1
    j 2f
1:  req 0, 1
2:  sd zero, EFFECT(s0)
    sd zero, SURFACE(s0)
    sw zero, PROVIDER(s0)
    sd zero, WIDTH(s0)
3:  leave aui_wl_clear

function aui_wl_capabilities
    beqz a0, 1f
    ld t0, EXT(a0)
    bne t0, a1, 1f
    sw a2, CAPS(a0)
    andi t0, a2, 1
    bnez t0, 1f
    lw t0, PROVIDER(a0)
    li t1, 1
    bne t0, t1, 1f
    tail aui_wl_clear
1:  ret
endfunc aui_wl_capabilities

.macro match manager,offset,other
    ld t0, \offset(s0)
    bnez t0, \other
    lla a2, \manager
    ld a6, 0(a2)
    mv t0, a6
    mv t1, a3
1:  lbu t2, 0(t0)
    lbu t3, 0(t1)
    bne t2, t3, \other
    addi t0, t0, 1
    addi t1, t1, 1
    bnez t2, 1b
    li s2, \offset
    j .Lbind
.endm
enter aui_wl_global
    beqz s0, .Lglobal_done
    beqz a1, .Lglobal_done
    beqz a3, .Lglobal_done
    beqz a4, .Lglobal_done
    mv s1, a2
    mv a0, a1
    match .Lext_manager, EXT, .Lkde
.Lkde:
    match .Lkde_manager, KDE, .Lglobal_done
.Lbind:
    li a1, 0
    li a3, 1
    li a4, 0
    mv a5, s1
    li a7, 1
    sd zero, 0(sp)
    call wl_proxy_marshal_flags
    beqz a0, .Lglobal_done
    add t0, s0, s2
    sd a0, 0(t0)
    beqz s2, 2f
    sw s1, KDE_ID(s0)
    j .Lglobal_done
2:  lla a1, .Llistener
    mv a2, s0
    call wl_proxy_add_listener
    bnez a0, 3f
    sw s1, EXT_ID(s0)
    j .Lglobal_done
3:  ld a0, EXT(s0)
    req 0, 1
    sd zero, EXT(s0)
.Lglobal_done:
    leave aui_wl_global

enter aui_wl_remove
    beqz s0, 4f
    mv s1, a1
    ld t0, EXT(s0)
    beqz t0, 2f
    lw t0, EXT_ID(s0)
    bne t0, s1, 2f
    lw t0, PROVIDER(s0)
    li t1, 1
    bne t0, t1, 1f
    call aui_wl_clear
1:  ld a0, EXT(s0)
    req 0, 1
    sd zero, EXT(s0)
    sw zero, EXT_ID(s0)
    sw zero, CAPS(s0)
2:  ld t0, KDE(s0)
    beqz t0, 4f
    lw t0, KDE_ID(s0)
    bne t0, s1, 4f
    lw t0, PROVIDER(s0)
    li t1, 2
    bne t0, t1, 3f
    mv a0, s0
    call aui_wl_clear
3:  ld a0, KDE(s0)
    call wl_proxy_destroy
    sd zero, KDE(s0)
    sw zero, KDE_ID(s0)
4:  leave aui_wl_remove

function aui_wl_available
    beqz a0, 2f
    ld t0, EXT(a0)
    beqz t0, 1f
    lw t0, CAPS(a0)
    andi t0, t0, 1
    beqz t0, 1f
    li a0, 1
    ret
1:  ld t0, KDE(a0)
    snez a0, t0
    slli a0, a0, 1
2:  ret
endfunc aui_wl_available

enter aui_wl_apply
    beqz s0, .Lfail
    beqz a5, .Ldisable
    beqz a1, .Ldisable
    beqz a2, .Ldisable
    blez a3, .Ldisable
    blez a4, .Ldisable
    mv s1, a1
    mv s2, a2
    mv s3, a3
    mv s4, a4
    call aui_wl_available
    beqz a0, .Ldisable
    mv s5, a0
    lw t0, PROVIDER(s0)
    bne t0, s5, .Lreplace
    ld t0, SURFACE(s0)
    bne t0, s2, .Lreplace
    ld t0, EFFECT(s0)
    beqz t0, .Lregion
    lw t0, WIDTH(s0)
    bne t0, s3, .Lregion
    lw t0, HEIGHT(s0)
    beq t0, s4, .Lsuccess
    j .Lregion
.Lreplace:
    mv a0, s0
    call aui_wl_clear
.Lregion:
    mv a0, s1
    call wl_proxy_get_version
    mv a3, a0
    mv a0, s1
    li a1, 1
    la a2, wl_region_interface
    li a4, 0
    li a5, 0
    call wl_proxy_marshal_flags
    beqz a0, .Ldisable
    mv s1, a0
    ld t0, EFFECT(s0)
    bnez t0, .Ladd
    ld a0, EXT(s0)
    lla a2, .Lext_surface
    li a1, 1
    beq s5, a1, 1f
    ld a0, KDE(s0)
    lla a2, .Lkde_surface
    li a1, 0
1:  li a3, 1
    li a4, 0
    li a5, 0
    mv a6, s2
    call wl_proxy_marshal_flags
    beqz a0, .Lrelease
    sd a0, EFFECT(s0)
    sd s2, SURFACE(s0)
    sw s5, PROVIDER(s0)
.Ladd:
    mv a0, s1
    call wl_proxy_get_version
    mv a3, a0
    mv a0, s1
    li a1, 1
    li a2, 0
    li a4, 0
    li a5, 0
    li a6, 0
    mv a7, s3
    sd s4, 0(sp)
    call wl_proxy_marshal_flags
    ld a0, EFFECT(s0)
    mv a5, s1
    req 1
    li t0, 2
    bne s5, t0, 2f
    ld a0, EFFECT(s0)
    req 0
2:  sw s3, WIDTH(s0)
    sw s4, HEIGHT(s0)
.Lrelease:
    mv a0, s1
    call wl_proxy_get_version
    mv a3, a0
    mv a0, s1
    li a1, 0
    li a2, 0
    li a4, 1
    call wl_proxy_marshal_flags
    ld t0, EFFECT(s0)
    beqz t0, .Lfail
.Lsuccess:
    li a0, 1
    j .Lresult
.Ldisable:
    mv a0, s0
    call aui_wl_clear
.Lfail:
    li a0, 0
.Lresult:
    leave aui_wl_apply

enter aui_wl_dispose
    beqz s0, 1f
    call aui_wl_clear
    mv a0, s0
    lw a1, EXT_ID(s0)
    call aui_wl_remove
    mv a0, s0
    lw a1, KDE_ID(s0)
    call aui_wl_remove
1:  leave aui_wl_dispose
