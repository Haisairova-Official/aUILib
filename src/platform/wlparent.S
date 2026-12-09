/* zxdg_exporter_v2 v1. An export has its own event queue so obtaining the
 * handle never dispatches application callbacks on the default queue. */
#include "service_abi.inc"
#include "wlstate.inc"
.section .rodata
.Lname: .asciz "zxdg_exporter_v2"
.Lexported: .asciz "zxdg_exported_v2"
.Ldestroy: .asciz "destroy"
.Ltoplevel: .asciz "export_toplevel"
.Lhandle: .asciz "handle"
.Lno: .asciz "no"
.Ltext: .asciz "s"
.Lempty: .asciz ""
.Lformat: .asciz "wayland:%s"
.section .data.rel.ro,"aw"
.balign 8
.Lmanager:
    .quad .Lname
    .long 1,2
    .quad .Lrequests
    .long 0,0
    .quad 0
.Lrequests:
    .quad .Ldestroy,.Lempty,0
    .quad .Ltoplevel,.Lno,.Ltypes
.Ltypes:
    .quad .Lobject,wl_surface_interface
.Lobject:
    .quad .Lexported
    .long 1,1
    .quad .Lrequests
    .long 1,0
    .quad .Levents
.Levents:
    .quad .Lhandle,.Ltext,.Larg
.Larg: .quad 0
.Llistener: .quad .Lgot
.macro state
    imm V5,WP_EXPORTER
#if defined(__x86_64__)
    add rbp,r12
#elif defined(__aarch64__)
    add x24,x24,x19
#else
    add s5,s5,s0
#endif
.endm
.macro req op,drop
    imm P1,\op
    imm P3,1
    imm P4,\drop
    plus P5,SP,0
    invoke wl_proxy_marshal_array_flags
.endm
.hidden aui_parent_global,aui_parent_remove,aui_parent_dispose
.globl aui_parent_global,aui_parent_remove,aui_parent_dispose
.globl aui_window_export,aui_window_unexport
enter_service aui_parent_global
    moveq V0,P0
    moveq V1,P1
    state
    getq RV,V5,0
    nz RV,.Lbound
    moveq P0,P2
    localaddr P1,.Lname
    invoke strcmp
    nonzero32 .Lbound
    putq V1,SP,0
    localaddr P1,.Lname
    putq P1,SP,8
    imm P1,1
    putq P1,SP,16
    imm P1,0
    putq P1,SP,24
    getq P0,V0,REG
    localaddr P2,.Lmanager
    req 0,0
    putq RV,V5,0
    putq V1,V5,24
.Lbound:
    return_service
enter_service aui_parent_remove
    moveq V0,P0
    state
    getq RV,V5,24
#if defined(__x86_64__)
    cmp eax,esi
    jne 1f
#elif defined(__aarch64__)
    cmp w0,w1
    b.ne 1f
#else
    bne a0,a1,1f
#endif
    moveq P0,V0
    invoke aui_parent_dispose
1:  return_service
enter_service .Lgot
    moveq V0,P0
    state
    getq RV,V5,16
    nz RV,1f
    z P2,1f
    getbyte RV,P2
    z RV,1f
    plus P0,V5,16
    localaddr P1,.Lformat
    invoke asprintf
1:  return_service
enter_service aui_window_export
    moveq V0,P0
    z V0,.Lunavailable
    state
    getq RV,V5,16
    nz RV,.Lreturn
    getq V1,V5,0
    z V1,.Lunavailable
    getq RV,V0,TOP
    z RV,.Lunavailable
    getq P0,V0,DISPLAY
    invoke wl_display_create_queue
    moveq V2,RV
    z V2,.Lunavailable
    imm P1,0
    putq P1,SP,0
    getq P1,V0,SURF
    putq P1,SP,8
    moveq P0,V1
    localaddr P2,.Lobject
    req 1,0
    moveq V3,RV
    z V3,.Ldropqueue
    putq V3,V5,8
    moveq P0,V3
    moveq P1,V2
    invoke wl_proxy_set_queue
    moveq P0,V3
    localaddr P1,.Llistener
    moveq P2,V0
    invoke wl_proxy_add_listener
    failneg .Lrestore
    getq P0,V0,DISPLAY
    moveq P1,V2
    invoke wl_display_roundtrip_queue
.Lrestore:
    moveq P0,V3
    imm P1,0
    invoke wl_proxy_set_queue
.Ldropqueue:
    moveq P0,V2
    invoke wl_event_queue_destroy
    getq RV,V5,16
    nz RV,.Lreturn
    moveq P0,V0
    invoke aui_window_unexport
.Lunavailable:
    imm RV,0
.Lreturn:
    return_service
enter_service aui_window_unexport
    moveq V0,P0
    z V0,2f
    state
    getq P0,V5,8
    z P0,1f
    imm P2,0
    req 0,1
1:  getq P0,V5,16
    invoke free
    imm RV,0
    putq RV,V5,8
    putq RV,V5,16
2:  return_service
enter_service aui_parent_dispose
    moveq V0,P0
    state
    invoke aui_window_unexport
    getq P0,V5,0
    z P0,1f
    imm P2,0
    req 0,1
1:  imm RV,0
    putq RV,V5,0
    putq RV,V5,24
    return_service
