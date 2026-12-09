/* One private connection per request. Subscribe before OpenFile/OpenURI.
 * Keep the reply and the first matching early signal alive independently.
 * Resolve libsystemd at runtime so absence cannot prevent application start. */
#include "service_abi.inc"
.equ BUS,0
.equ CALLMSG,8
.equ REPLY,16
.equ EARLY,24
.equ URI,32
.equ STATUS,40
.equ KIND,344
.equ DLL,48
.equ PATHPTR,56
.equ PATHBUF,64
.equ TOKEN,320
.equ RANDOM,352
.equ API,360
.section .rodata
.Lsoname: .asciz "libsystemd.so.0"
.Ldestination: .asciz "org.freedesktop.portal.Desktop"
.Lpath: .asciz "/org/freedesktop/portal/desktop"
.Lrequest: .asciz "org.freedesktop.portal.Request"
.Lclose: .asciz "Close"
.Lmatch: .asciz "type='signal',sender='org.freedesktop.portal.Desktop',interface='org.freedesktop.portal.Request',member='Response'"
.Lwatch: .asciz "type='signal',sender='org.freedesktop.DBus',interface='org.freedesktop.DBus',member='NameOwnerChanged',arg0='org.freedesktop.portal.Desktop'"
.Lformat: .asciz "/org/freedesktop/portal/desktop/request/%s/%s"
.Luuid: .asciz "aui%016lx"
.Lhandle: .asciz "handle_token"
.Lss: .asciz "ss"
.Lsss: .asciz "sss"
.Lsv: .asciz "{sv}"
.Ls: .asciz "s"
.Lo: .asciz "o"
.Lu: .asciz "u"
.Lsignal: .asciz "ua{sv}"
.Lwayland: .asciz "wayland:"
.Lx11: .asciz "x11:"
.Lhex: .asciz "0123456789abcdefABCDEF"
#ifdef AUI_PLATFORM_PORTALFILE
.Luris: .asciz "uris"
.Ldir: .asciz "directory"
.Lbool: .asciz "b"
.Lpair: .asciz "sv"
.Larray: .asciz "as"
.Lvariant: .asciz "v"
#endif
/* The per-request table avoids a mutable process-global loader and races. */
.set cursor,API
.macro entry n
    .equ addr_\n,cursor
    .set cursor,cursor+8
    .asciz "sd_bus_\n"
.endm
.Lnames:
    entry open_user
    entry get_unique_name
    entry add_match
    entry message_new_method_call
    entry message_append
    entry message_open_container
    entry message_close_container
    entry call_async
    entry message_unref
    entry message_ref
    entry message_get_sender
    entry message_get_path
    entry message_has_signature
    entry message_read
    entry get_fd
    entry get_events
    entry get_timeout
    entry process
    entry send
    entry message_set_expect_reply
    entry flush_close_unref
#ifdef AUI_PLATFORM_PORTALFILE
    entry message_enter_container
    entry message_exit_container
    entry message_skip
#endif
    .byte 0
.equ BYTES,cursor
.macro bus f
#if defined(__x86_64__)
    xor eax,eax
    call qword ptr [r12+addr_\f]
#elif defined(__aarch64__)
    ldr x16,[x19,addr_\f]
    blr x16
#else
    ld t6,addr_\f(s0)
    jalr t6
#endif
.endm
.hidden aui_portal_begin
.globl aui_portal_begin,aui_portal_free,aui_portal_poll
enter_service aui_portal_begin
    moveq V1,P0
    moveq V2,P1
    moveq V3,P2
    moveq V4,P3
    moveq V5,P4
    z V1,.Lnull
    z V2,.Lnull
    getbyte RV,V2
    z RV,.Lnull
    getbyte RV,V1
    z RV,.Lallocate
    moveq P0,V1
    localaddr P1,.Lwayland
    imm P2,8
    invoke strncmp
    nonzero32 .Lcheckx
    plus P1,V1,8
    getbyte RV,P1
    z RV,.Lnull
    branch .Lallocate
.Lcheckx:
    moveq P0,V1
    localaddr P1,.Lx11
    imm P2,4
    invoke strncmp
    nonzero32 .Lnull
    plus P0,V1,4
    localaddr P1,.Lhex
    invoke strspn
    z RV,.Lnull
#if defined(__x86_64__)
    cmp rax,8
    ja .Lnull
    lea rdx,[r13+rax+4]
#elif defined(__aarch64__)
    cmp x0,8
    b.hi .Lnull
    add x2,x20,x0
    add x2,x2,4
#else
    li a2,8
    bgtu a0,a2,.Lnull
    add a2,s1,a0
    addi a2,a2,4
#endif
    getbyte RV,P2
    nz RV,.Lnull
.Lallocate:
    imm P0,1
    imm P1,BYTES
    invoke calloc
    moveq V0,RV
    z V0,.Lnull
    putq V5,V0,KIND
    localaddr P0,.Lsoname
    imm P1,2
    invoke dlopen
    putq RV,V0,DLL
    z RV,.Ldiscard
    localaddr V5,.Lnames
    plus P1,V0,API
    putq P1,SP,0
.Lresolve:
    getq P0,V0,DLL
    moveq P1,V5
    invoke dlsym
    z RV,.Ldiscard
    getq P1,SP,0
    putq RV,P1,0
    plus P1,P1,8
    putq P1,SP,0
1:  getbyte RV,V5
    nextbyte V5
    nz RV,1b
    getbyte RV,V5
    nz RV,.Lresolve
    moveq P0,V0
    bus open_user
    failneg .Ldiscard
    getq P0,V0,BUS
    plus P1,SP,8
    bus get_unique_name
    failneg .Ldiscard
    plus P0,V0,RANDOM
    imm P1,8
    imm P2,1
    invoke getrandom
    ifne RV,8,.Ldiscard
    plus P0,V0,TOKEN
    imm P1,32
    localaddr P2,.Luuid
    getq P3,V0,RANDOM
    invoke snprintf
    faille .Ldiscard
    plus P0,V0,PATHBUF
    imm P1,256
    localaddr P2,.Lformat
    getq P3,SP,8
    nextbyte P3
    plus P4,V0,TOKEN
    invoke snprintf
    faille .Ldiscard
    plus V5,V0,PATHBUF
    putq V5,V0,PATHPTR
1:  moveq P0,V5
    imm P1,46
    invoke strchr
    z RV,2f
#if defined(__x86_64__)
    mov byte ptr [rax],95
#elif defined(__aarch64__)
    mov w9,95
    strb w9,[x0]
#else
    li t1,95
    sb t1,0(a0)
#endif
    branch 1b
2:  getq P0,V0,BUS
    imm P1,0
    localaddr P2,.Lmatch
    localaddr P3,.Lresponse
    moveq P4,V0
    bus add_match
    failneg .Ldiscard
    getq P0,V0,BUS
    imm P1,0
    localaddr P2,.Lwatch
    localaddr P3,.Lowner
    moveq P4,V0
    bus add_match
    failneg .Ldiscard
    getq P0,V0,BUS
    plus P1,V0,CALLMSG
    localaddr P2,.Ldestination
    localaddr P3,.Lpath
    moveq P4,V3
    moveq P5,V4
    bus message_new_method_call
    failneg .Ldiscard
    getq V5,V0,CALLMSG
    moveq P0,V5
    localaddr P1,.Lss
    moveq P2,V1
    moveq P3,V2
    bus message_append
    failneg .Ldiscard
    moveq P0,V5
    imm P1,97
    localaddr P2,.Lsv
    bus message_open_container
    failneg .Ldiscard
    moveq P0,V5
    localaddr P1,.Lsv
    localaddr P2,.Lhandle
    localaddr P3,.Ls
    plus P4,V0,TOKEN
    bus message_append
    failneg .Ldiscard
#ifdef AUI_PLATFORM_PORTALFILE
    getint RV,V0,KIND
    ifne RV,2,1f
    moveq P0,V5
    localaddr P1,.Lsv
    localaddr P2,.Ldir
    localaddr P3,.Lbool
    imm P4,1
    bus message_append
    failneg .Ldiscard
#endif
1:  moveq P0,V5
    bus message_close_container
    failneg .Ldiscard
    getq P0,V0,BUS
    imm P1,0
    moveq P2,V5
    localaddr P3,.Lreply
    moveq P4,V0
    imm P5,0
    bus call_async
    failneg .Ldiscard
    moveq RV,V0
    branch .Lcreated
.Ldiscard:
    putint -1,V0,STATUS
    moveq P0,V0
    invoke aui_portal_free
.Lnull:
    imm RV,0
.Lcreated:
    return_service

/* sd-bus callbacks receive (message, userdata, error). No host callback
 * or window is ever retained. A cancelled handle owns no outstanding work. */
enter_service .Lreply
    moveq V0,P1
    moveq V1,P0
    localaddr P1,.Lo
    bus message_has_signature
    faille .Lfailure
    moveq P0,V1
    localaddr P1,.Lo
    plus P2,V0,PATHPTR
    bus message_read
    faille .Lfailure
    moveq P0,V1
    bus message_ref
    putq RV,V0,REPLY
    getq V1,V0,EARLY
    nz V1,.Lparse
    branch .Lhandled

enter_service .Lowner
    putq P0,SP,48
    moveq V0,P1
    getint RV,V0,STATUS
    nz RV,.Lhandled
    getq V1,V0,REPLY
    z V1,.Lhandled
    moveq P0,V1
    bus message_get_sender
    moveq V2,RV
    z V2,.Lfailure
    /* Retrieve the owner-change message after checking the reply sender. */
    getq P0,SP,48
    localaddr P1,.Lsss
    plus P2,SP,8
    plus P3,SP,16
    plus P4,SP,24
    bus message_read
    faille .Lhandled
    getq P0,SP,16
    moveq P1,V2
    invoke strcmp
    zero32 .Lfailure
    branch .Lhandled

enter_service .Lresponse
    moveq V1,P0
    moveq V0,P1
    getint RV,V0,STATUS
    nz RV,.Lhandled
    moveq P0,V1
    bus message_get_path
    z RV,.Lhandled
    moveq P0,RV
    getq RV,V0,REPLY
    nz RV,.Lparse
    getq RV,V0,EARLY
    nz RV,.Lhandled
    moveq P0,V1
    bus message_ref
    putq RV,V0,EARLY
    branch .Lhandled
.Lparse:
    getq P0,V0,REPLY
    bus message_get_sender
    moveq V2,RV
    z V2,.Lfailure
    moveq P0,V1
    bus message_get_sender
    z RV,.Lhandled
    moveq P0,RV
    moveq P1,V2
    invoke strcmp
    nonzero32 .Lhandled
    moveq P0,V1
    bus message_get_path
    moveq P0,RV
    getq P1,V0,PATHPTR
    invoke strcmp
    nonzero32 .Lhandled
    moveq P0,V1
    localaddr P1,.Lsignal
    bus message_has_signature
    faille .Lfailure
    moveq P0,V1
    localaddr P1,.Lu
    plus P2,SP,0
    bus message_read
    faille .Lfailure
    getint RV,SP,0
    ifeq RV,1,.Lcancel
    nz RV,.Lfailure
#ifdef AUI_PLATFORM_PORTALFILE
    getint RV,V0,KIND
    z RV,.Lsuccess
    moveq P0,V1
    imm P1,97
    localaddr P2,.Lsv
    bus message_enter_container
    faille .Lfailure
.Ldict:
    moveq P0,V1
    imm P1,101
    localaddr P2,.Lpair
    bus message_enter_container
    faille .Lfailure
    moveq P0,V1
    localaddr P1,.Ls
    plus P2,SP,8
    bus message_read
    faille .Lfailure
    getq P0,SP,8
    localaddr P1,.Luris
    invoke strcmp
    zero32 .Lfound
    moveq P0,V1
    localaddr P1,.Lvariant
    bus message_skip
    faille .Lfailure
    moveq P0,V1
    bus message_exit_container
    failneg .Lfailure
    branch .Ldict
.Lfound:
    moveq P0,V1
    imm P1,118
    localaddr P2,.Larray
    bus message_enter_container
    faille .Lfailure
    moveq P0,V1
    imm P1,97
    localaddr P2,.Ls
    bus message_enter_container
    faille .Lfailure
    moveq P0,V1
    localaddr P1,.Ls
    plus P2,SP,0
    bus message_read
    faille .Lfailure
    getq P0,SP,0
    getbyte V2,P0
    z V2,.Lfailure
    invoke strdup
    putq RV,V0,URI
    z RV,.Lfailure
#endif
.Lsuccess:
    putint 1,V0,STATUS
    branch .Lhandled
.Lcancel:
    putint 2,V0,STATUS
    branch .Lhandled
.Lfailure:
    putint -1,V0,STATUS
.Lhandled:
    imm RV,1
    return_service

enter_service aui_portal_poll
    moveq V0,P0
    moveq V1,P1
    z V0,.Linvalid
    z V1,.Linvalid
    getq V2,V0,BUS
    imm V3,0
.Lloop:
    getint RV,V0,STATUS
    nz RV,.Lexit
    moveq P0,V2
    imm P1,0
    bus process
    failneg .Lbroken
    zero32 .Lwait
    nextbyte V3
    ifne V3,64,.Lloop
    getint RV,V0,STATUS
    nz RV,.Lexit
.Lwait:
    moveq P0,V2
    bus get_fd
    failneg .Lbroken
    result32 RV,V1,8
    moveq P0,V2
    bus get_events
    failneg .Lbroken
    result32 RV,V1,12
    moveq P0,V2
    moveq P1,V1
    bus get_timeout
    failneg .Lbroken
    ifne V3,64,1f
    imm RV,1
    putq RV,V1,0
1:  imm RV,0
    branch .Lexit
.Lbroken:
    putint -1,V0,STATUS
.Linvalid:
    imm RV,-1
.Lexit:
    return_service

enter_service aui_portal_free
    moveq V0,P0
    z V0,.Lend
    getq V1,V0,BUS
    z V1,.Lunload
    getint RV,V0,STATUS
    nz RV,.Lrelease
    moveq P0,V1
    plus P1,SP,0
    localaddr P2,.Ldestination
    getq P3,V0,PATHPTR
    localaddr P4,.Lrequest
    localaddr P5,.Lclose
    bus message_new_method_call
    failneg .Lrelease
    getq P0,SP,0
    imm P1,0
    bus message_set_expect_reply
    moveq P0,V1
    getq P1,SP,0
    imm P2,0
    bus send
    getq P0,SP,0
    bus message_unref
.Lrelease:
    getq P0,V0,CALLMSG
    bus message_unref
    getq P0,V0,REPLY
    bus message_unref
    getq P0,V0,EARLY
    bus message_unref
    moveq P0,V1
    bus flush_close_unref
    getq P0,V0,URI
    invoke free
.Lunload:
    getq P0,V0,DLL
    z P0,1f
    invoke dlclose
1:  moveq P0,V0
    invoke free
.Lend:
    return_service
