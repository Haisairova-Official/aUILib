/* zxdg_decoration_manager_v1 version 1, xdg-decoration-unstable-v1.xml.
 * The xdg_toplevel type is shared with the window backend. */
.hidden aui_decoration_top_type
.section .rodata
.Lmanager_name: .asciz "zxdg_decoration_manager_v1"
.Ldecoration_name: .asciz "zxdg_toplevel_decoration_v1"
.Ldestroy_name: .asciz "destroy"
.Lget_name: .asciz "get_toplevel_decoration"
.Lset_name: .asciz "set_mode"
.Lunset_name: .asciz "unset_mode"
.Lmode_name: .asciz "configure"
.Lempty_sig: .asciz ""
.Lobject_sig: .asciz "no"
.Lmode_sig: .asciz "u"
.section .data.rel.ro,"aw"
.balign 8
.Lmanager:
    .quad .Lmanager_name
    .long 1, 2
    .quad .Lmanager_requests
    .long 0, 0
    .quad 0
.Lmanager_requests:
    .quad .Ldestroy_name, .Lempty_sig, 0
    .quad .Lget_name, .Lobject_sig, .Lget_types
.Lget_types: .quad .Ldecoration, aui_decoration_top_type
.Ldecoration:
    .quad .Ldecoration_name
    .long 1, 3
    .quad .Lrequests
    .long 1, 0
    .quad .Levents
.Lrequests:
    .quad .Ldestroy_name, .Lempty_sig, 0
    .quad .Lset_name, .Lmode_sig, .Lscalar
    .quad .Lunset_name, .Lempty_sig, 0
.Levents: .quad .Lmode_name, .Lmode_sig, .Lscalar
.Lscalar: .quad 0
.Llistener: .quad .Lconfigure_mode
.text
