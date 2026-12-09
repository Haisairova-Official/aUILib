/* Shared Wayland v1 wire descriptors and 64-bit state offsets. */
.equ EXT,0
.equ KDE,8
.equ EFFECT,16
.equ SURFACE,24
.equ EXT_ID,32
.equ KDE_ID,36
.equ CAPS,40
.equ PROVIDER,44
.equ WIDTH,48
.equ HEIGHT,52

.section .rodata
.Lext_name: .asciz "ext_background_effect_manager_v1"
.Lext_len = . - .Lext_name
.Lkde_name: .asciz "org_kde_kwin_blur_manager"
.Lkde_len = . - .Lkde_name
.Lext_obj: .asciz "ext_background_effect_surface_v1"
.Lkde_obj: .asciz "org_kde_kwin_blur"
.Ldestroy: .asciz "destroy"
.Lblur: .asciz "set_blur_region"
.Lget: .asciz "get_background_effect"
.Lcaps: .asciz "capabilities"
.Lcommit: .asciz "commit"
.Lset: .asciz "set_region"
.Lrelease_name: .asciz "release"
.Lcreate: .asciz "create"
.Lunset: .asciz "unset"
.Lempty: .asciz ""
.Lnullable: .asciz "?o"
.Lnew: .asciz "no"
.Luint: .asciz "u"
.section .data.rel.ro,"aw",%progbits
.p2align 3
.Llistener: .quad aui_wl_capabilities
.Lregion_type: .quad wl_region_interface
.Lflags_type: .quad 0
.Lext_types: .quad .Lext_surface,wl_surface_interface
.Lkde_types: .quad .Lkde_surface,wl_surface_interface
.Lext_ops:
    .quad .Ldestroy,.Lempty,0
    .quad .Lblur,.Lnullable,.Lregion_type
.Lext_req:
    .quad .Ldestroy,.Lempty,0
    .quad .Lget,.Lnew,.Lext_types
.Lext_events: .quad .Lcaps,.Luint,.Lflags_type
.Lkde_ops:
    .quad .Lcommit,.Lempty,0
    .quad .Lset,.Lnullable,.Lregion_type
    .quad .Lrelease_name,.Lempty,0
.Lkde_req:
    .quad .Lcreate,.Lnew,.Lkde_types
    .quad .Lunset,.Lnew+1,.Lkde_types+8
.macro interface name, count, requests, events=0, table=0
    .quad \name
    .long 1,\count
    .quad \requests
    .long \events,0
    .quad \table
.endm
.Lext_surface: interface .Lext_obj,2,.Lext_ops
.Lext_manager: interface .Lext_name,2,.Lext_req,1,.Lext_events
.Lkde_surface: interface .Lkde_obj,3,.Lkde_ops
.Lkde_manager: interface .Lkde_name,2,.Lkde_req
