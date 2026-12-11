/* Common handwritten GAS for the three Linux ABIs. The wrappers provide load,
 * branch and C-call instructions. B = bridge, N = exported node. U,V,W,Y
 * are callee saved. T,Z are scratch. R aliases A0 on AArch64 and RV64. */
.macro proc name,export=0
    .section .text.\name,"ax",%progbits
    .p2align 2
    .if \export
    .globl \name
    .endif
    .type \name,%function
\name:
    frame
.endm
.macro finish name
    done
    .size \name,.-\name
.endm
.macro neq a,b,l
    be \a,\b,.Lequal\@
    jump \l
.Lequal\@:
.endm
.macro zero b,o
    li T,0
    writep T,\b,\o
.endm
.macro stnum n,b,o
    li T,\n
    writei T,\b,\o
.endm
.macro call1 fn,reg
    mv A0,\reg
    invoke \fn
.endm
.macro ifcall fn,reg
    bz \reg,.Lskip\@
    call1 \fn,\reg
.Lskip\@:
.endm
/* Sign-extend C int results and the caller's node count before 64-bit tests. */
.macro sint reg
#if defined(__x86_64__)
    .ifc \reg,R
    movsxd \reg,eax
    .else
    .ifc \reg,Y
    movsxd \reg,ebp
    .else
    .error "sint requires R or Y"
    .endif
    .endif
#else
    mv T,\reg
    writei T,SP,56
    readi \reg,SP,56
#endif
.endm
.macro same str,label
#if defined(__x86_64__)
    .pushsection .rodata.str1.1,"aMS",%progbits,1
#else
    .pushsection .rodata
#endif
.Lmatch\@: .asciz "\str"
    .popsection
    addr A1,.Lmatch\@
    call1 strcmp,U
#if defined(__x86_64__)
    test eax,eax
    jz \label
#else
    sint R
    bz R,\label
#endif
.endm
/* Bridge header and in-place synthetic application root. */
.equ CONN,0
.equ CTX,8
.equ XML,16
.equ BUS,24
.equ CALLBACK,32
.equ DATA,40
.equ LAST,48
.equ DESKTOP,56
.equ REGPATH,64
.equ APPID,72
.equ ROOT,80
/* Node begins with a sanitized AuiSemantic. */
.equ ID,0
.equ PARENT,4
.equ ROLE,8
.equ SEMFLAGS,12
.equ NAME,32
.equ VALUE,40
.equ ACTION,48
.equ CARET,52
.equ ANCHOR,56
.equ LEVEL,60
.equ BRIDGE,64
.equ PATH,72
.equ UP,80
.equ NEXT,88
.equ FIRST,96
.equ TAIL,104
.equ COUNT,112
.equ INDEX,116
.equ KIND,120
.equ IFACES,124
.equ REGIDS,128
.equ CHARS,156
.equ CURSOR,160
.equ MARK,164
.equ NODE,176

/* Find a stable ID among initialized entries, including the application. */
proc .Lfind
    plus N,A0,ROOT
    readp U,A0,LAST
.Lscan:
    be N,U,.Lmissing
    readi T,N,ID
    be T,A1,.Lfound
    plus N,N,NODE
    jump .Lscan
.Lmissing:
    li N,0
.Lfound:
    mv R,N
finish .Lfind

/* Never read a private value. Strings crossing the bus require validated
 * UTF-8. The bridge owns copies, including when the caller edits in place. */
proc .Lcopy
    mv N,A1
    invoke aui_semantic_snapshot
    bz R,.Lbadcopy
    readp U,N,NAME
    bnz U,.Lcheckname
    addr U,.Lempty
.Lcheckname:
    readp V,N,VALUE
    zero N,NAME
    zero N,VALUE
    li A1,-1
    li A2,0
    call1 g_utf8_validate,U
    bz R,.Lbadcopy
    bnz V,.Lcheckvalue
    addr V,.Lempty
.Lcheckvalue:
    li A1,-1
    li A2,0
    call1 g_utf8_validate,V
    bz R,.Lbadcopy
    call1 g_strdup,U
    writep R,N,NAME
    call1 g_strdup,V
    writep R,N,VALUE
    li R,1
    jump .Lcopyret
.Lbadcopy:
    li R,0
.Lcopyret:
finish .Lcopy

/* Convert valid byte positions to Unicode scalar offsets. Invalid byte
 * indices, including positions in the middle of a codepoint, become 0. */
proc .Lpositions
    mv N,A0
    readp V,N,VALUE
    call1 strlen,V
    mv W,R
    mv A1,W
    call1 g_utf8_strlen,V
    writei R,N,CHARS
    .macro offset src,dst
    readi U,N,\src
    stnum 0,N,\dst
    li Z,1
    less U,Z,.Loffsetdone\@
    less W,U,.Loffsetdone\@
    mv A1,U
    li A2,0
    call1 g_utf8_validate,V
    bz R,.Loffsetdone\@
    mv A1,U
    call1 g_utf8_strlen,V
    writei R,N,\dst
.Loffsetdone\@:
    .endm
    offset CARET,CURSOR
    offset ANCHOR,MARK
finish .Lpositions

/* Role and interface masks: Accessible, Application, Component, Action,
 * Text, EditableText, Value. Do not register text on protected nodes. */
proc .Lprepare
    mv B,A0
    mv U,A1
    readp N,B,LAST
    mv A1,N
    call1 .Lcopy,U
    bz R,.Lpreparefail
    readi A1,N,ID
    call1 .Lfind,B
    bnz R,.Lpreparefail
    readi A1,N,PARENT
    call1 .Lfind,B
    bz R,.Lpreparefail
    mv U,R
    writep U,N,UP
    writep B,N,BRIDGE
    readi Z,U,COUNT
    writei Z,N,INDEX
    plus Z,Z,1
    writei Z,U,COUNT
    readp T,U,TAIL
    bz T,.Lfirst
    writep N,T,NEXT
    jump .Llink
.Lfirst:
    writep N,U,FIRST
.Llink:
    writep N,U,TAIL
    readi A1,N,ID
    addr A0,.Lpath
    invoke g_strdup_printf
    writep R,N,PATH
    readi T,N,ROLE
    sum T,T,T
    sum T,T,T
    addr Z,.Lroles
    sum Z,Z,T
    readi T,Z
    writei T,N,KIND
    readi T,Z,36
    writei T,N,IFACES
    readi T,N,SEMFLAGS
    mask T,T,1
    bz T,.Lprepared
    readi Z,N,ROLE
    li T,2
    neq T,Z,.Lprepared
    stnum 40,N,KIND
    stnum 5,N,IFACES
.Lprepared:
    call1 .Lpositions,N
    plus T,N,NODE
    writep T,B,LAST
    li R,1
    jump .Lprepareout
.Lpreparefail:
    readp T,N,NAME
    ifcall g_free,T
    readp T,N,VALUE
    ifcall g_free,T
    li R,0
.Lprepareout:
finish .Lprepare

/* Call org.a11y.Bus.GetAddress on the session bus, or use an explicit bus.
 * Standalone connections must not terminate their host on a bus restart. */
proc .Lconnect
    mv U,A0
    mv Y,A1
    li V,0
    bnz U,.Lhaveaddress
    li A0,2
    li A1,0
    li A2,0
    invoke g_bus_get_sync
    bz R,.Lconnout
    mv W,R
    addr A1,.La11y
    addr A2,.La11ypath
    addr A3,.La11y
    addr A4,.Lgetaddr
    li A5,0
    addr T,.Lfstr
    arg6 T
    li T,0
    arg7 T
    dbus_tail
    call1 g_dbus_connection_call_sync,W
    mv V,R
    call1 g_object_unref,W
    bz V,.Lconnfail
    addr A1,.Lborrow
    plus A2,SP,64
    call1 g_variant_get,V
    readp U,SP,64
.Lhaveaddress:
    /* Have GIO deliver disconnection to our private pump, too. */
    call1 g_main_context_push_thread_default,Y
    li A1,9
    li A2,0
    li A3,0
    li A4,0
    call1 g_dbus_connection_new_for_address_sync,U
    mv W,R
    call1 g_main_context_pop_thread_default,Y
    ifcall g_variant_unref,V
    bz W,.Lconnfail
    li A1,0
    call1 g_dbus_connection_set_exit_on_close,W
    mv R,W
    jump .Lconnout
.Lconnfail:
    li R,0
.Lconnout:
finish .Lconnect

/* Walk the same mask both for registration and for GetInterfaces. */
proc .Linterfaces
    mv N,A0
    mv V,A1
    readp B,N,BRIDGE
    addr W,.Linterfaceset
    plus Y,N,REGIDS
.Lifloop:
    readi T,N,IFACES
    readi Z,W,0
    bz Z,.Lifok
    /* Each table entry contains one bit plus a relative string offset. */
    flagtest T,Z,.Lifnext
    readi A1,W,4
    sum A1,W,A1
    plus A1,A1,4
    bnz V,.Lifappend
    readp A0,B,XML
    invoke g_dbus_node_info_lookup_interface
    bz R,.Lifout
    mv A2,R
    readp A0,B,CONN
    readp A1,N,PATH
    addr A3,.Lvtable
    mv A4,N
    li A5,0
    li T,0
    arg6 T
    invoke g_dbus_connection_register_object
    bz R,.Lifout
    writei R,Y
    jump .Lifnext
.Lifappend:
    mv A2,A1
    addr A1,.Ls
    call1 g_variant_builder_add,V
.Lifnext:
    plus W,W,8
    plus Y,Y,4
    jump .Lifloop
.Lifok:
    li R,1
.Lifout:
finish .Linterfaces

proc aui_atspi_open,1
    mv U,A0
    mv V,A1
    mv W,A2
    mv Y,A3
    sint Y
    writep A4,SP,64
    writep A5,SP,72
    li T,0
    less Y,T,.Lopenfail
    bz U,.Lopenfail
    bz Y,.Lcountok
    bz W,.Lopenfail
.Lcountok:
    /* One stride for the bridge header and one for the synthetic root. */
    li A0,NODE
    plus A1,Y,2
    invoke g_try_malloc0_n
    bz R,.Lopenfail
    mv B,R
    readp T,SP,64
    writep T,B,CALLBACK
    readp T,SP,72
    writep T,B,DATA
    plus N,B,ROOT
    writep B,N,BRIDGE
    plus T,N,NODE
    writep T,B,LAST
    stnum 75,N,KIND
    stnum 3,N,IFACES
    stnum -1,N,INDEX
    li A1,-1
    li A2,0
    call1 g_utf8_validate,U
    bz R,.Lopencleanup
    call1 g_strdup,U
    writep R,N,NAME
    addr A0,.Lroot
    invoke g_strdup
    writep R,N,PATH
.Lnextnode:
    bz Y,.Lnodesready
    mv A1,W
    call1 .Lprepare,B
    bz R,.Lopencleanup
    plus Y,Y,-1
    plus W,W,64
    jump .Lnextnode
.Lnodesready:
    invoke g_main_context_new
    writep R,B,CTX
    mv A1,R
    call1 .Lconnect,V
    bz R,.Lopencleanup
    writep R,B,CONN
    call1 g_dbus_connection_get_unique_name,R
    writep R,B,BUS
    addr A0,.Lxml
    li A1,0
    invoke g_dbus_node_info_new_for_xml
    bz R,.Lopencleanup
    writep R,B,XML
    readp A0,B,CTX
    invoke g_main_context_push_thread_default
    readp U,B,LAST
.Lregister:
    li A1,0
    call1 .Linterfaces,N
    bz R,.Lregisterfail
    plus N,N,NODE
    neq N,U,.Lregister
    readp A1,B,BUS
    addr A2,.Lroot
    addr A0,.Lfref
    invoke g_variant_new
    mv A5,R
    readp A0,B,CONN
    addr A1,.Lregistry
    addr A2,.Lroot
    addr A3,.Lsocket
    addr A4,.Lembed
    addr T,.Lfref
    arg6 T
    li T,0
    arg7 T
    dbus_tail
    invoke g_dbus_connection_call_sync
    bz R,.Lregisterfail
    mv U,R
    addr A1,.Lfref
    plus A2,B,DESKTOP
    plus A3,B,REGPATH
    call1 g_variant_get,U
    call1 g_variant_unref,U
    readp A0,B,CTX
    invoke g_main_context_pop_thread_default
    mv R,B
    jump .Lopenout
.Lregisterfail:
    readp A0,B,CTX
    invoke g_main_context_pop_thread_default
.Lopencleanup:
    call1 aui_atspi_close,B
.Lopenfail:
    li R,0
.Lopenout:
finish aui_atspi_open

proc aui_atspi_close,1
    mv B,A0
    bz B,.Lclosed
    zero B,CALLBACK
    readp U,B,LAST
    plus N,B,ROOT
.Lunregnode:
    plus V,N,REGIDS
    plus W,V,28
.Lunregister:
    readi A1,V
    bz A1,.Lskipreg
    readp A0,B,CONN
    invoke g_dbus_connection_unregister_object
.Lskipreg:
    plus V,V,4
    neq V,W,.Lunregister
    plus N,N,NODE
    neq N,U,.Lunregnode
    readp V,B,CONN
    bz V,.Ldisconnected
    li A1,0
    li A2,0
    call1 g_dbus_connection_close_sync,V
    /* Drop queued invocations and the GIO closed signal before freeing
     * registration data. This private context has no application sources. */
.Ldrain:
    readp A0,B,CTX
    li A1,0
    invoke g_main_context_iteration
    bnz R,.Ldrain
    call1 g_object_unref,V
.Ldisconnected:
    plus N,B,ROOT
.Lfree:
    readp A0,N,NAME
    invoke g_free
    readp A0,N,VALUE
    invoke g_free
    readp A0,N,PATH
    invoke g_free
    plus N,N,NODE
    neq N,U,.Lfree
    readp T,B,XML
    ifcall g_dbus_node_info_unref,T
    readp T,B,CTX
    ifcall g_main_context_unref,T
    readp A0,B,DESKTOP
    invoke g_free
    readp A0,B,REGPATH
    invoke g_free
    call1 g_free,B
.Lclosed:
finish aui_atspi_close

proc aui_atspi_name,1
    mv R,A0
    bz R,.Lnameout
    readp R,R,BUS
.Lnameout:
finish aui_atspi_name

proc aui_atspi_dispatch,1
    mv B,A0
    mv U,A1
    bz B,.Lgone
    readp A0,B,CONN
    invoke g_dbus_connection_is_closed
    bnz R,.Lgone
    readp A0,B,CTX
    mv A1,U
    invoke g_main_context_iteration
    jump .Lpumped
.Lgone:
    li R,-1
.Lpumped:
finish aui_atspi_dispatch

#include "atspi_methods.inc"
#include "atspi_events.inc"
#include "atspi_data.inc"
