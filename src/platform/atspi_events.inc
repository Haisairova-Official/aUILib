/* (node, signal, detail, detail1, detail2, floating GVariant payload).
 * Registry subscriptions are routed by the accessibility bus itself. */
proc .Lemit
    mv N,A0
    mv U,A1
    readp B,N,BRIDGE
    mv A1,A2
    mv A2,A3
    mv A3,A4
    mv A4,A5
    li A5,0
    addr A0,.Lsignal
    invoke g_variant_new
    mv A5,R
    readp A0,B,CONN
    li A1,0
    readp A2,N,PATH
    addr A3,.Lobject
    mv A4,U
    li T,0
    arg6 T
    invoke g_dbus_connection_emit_signal
finish .Lemit

/* Publish a state transition once. Repainting identical snapshots is silent. */
.macro statechange bit,detail,inverted=0
    readi T,SP,132
    mask T,T,\bit
    readi Z,N,SEMFLAGS
    mask Z,Z,\bit
    be T,Z,.Lstateunchanged\@
    li Y,\inverted
    bz Z,.Lstatezero\@
    li Y,1-\inverted
.Lstatezero\@:
    li A0,0
    invoke g_variant_new_int32
    mv A5,R
    li A4,0
    mv A3,Y
    addr A2,\detail
    addr A1,.Lstate
    call1 .Lemit,N
.Lstateunchanged\@:
.endm
.macro emitempty what,detail
    li A0,0
    invoke g_variant_new_int32
    mv A5,R
    li A4,0
    mv A3,\detail
    addr A2,.Lempty
    addr A1,\what
    call1 .Lemit,N
.endm
proc aui_atspi_update,1
    mv B,A0
    mv U,A1
    bz B,.Lupdatefail
    bz U,.Lupdatefail
    readi A1,U,ID
    bz A1,.Lupdatefail
    call1 .Lfind,B
    bz R,.Lupdatefail
    mv N,R
    readi T,U,PARENT
    readi Z,N,PARENT
    neq T,Z,.Lupdatefail
    readi T,U,ROLE
    readi Z,N,ROLE
    neq T,Z,.Lupdatefail
    readi T,U,SEMFLAGS
    readi Z,N,SEMFLAGS
    writei Z,SP,132
    mask T,T,1
    mask Z,Z,1
    neq T,Z,.Lupdatefail
    plus A1,SP,64
    call1 .Lcopy,U
    bz R,.Lupdatefail
    /* Preserve the old strings and scalar offsets while installing the new
     * snapshot. All method handlers now see the new state, including when
     * dispatching an immediate AT-SPI query after a focus event. */
    readp U,N,NAME
    readp V,N,VALUE
    readi T,N,CHARS
    writei T,SP,136
    readi T,N,CURSOR
    writei T,SP,140
    readi T,N,MARK
    writei T,SP,144
    readi T,N,LEVEL
    writei T,SP,148
    mv A0,N
    plus A1,SP,64
    li A2,64
    invoke memcpy
    call1 .Lpositions,N
    statechange 4,.Lfocused
    statechange 8,.Lchecked
    statechange 2,.Lenabled,1
    statechange 16,.Lshowing,1
    readp A1,N,NAME
    call1 strcmp,U
    sint R
    bz R,.Lsamename
    readp A0,N,NAME
    invoke g_variant_new_string
    mv A5,R
    li A4,0
    li A3,0
    addr A2,.Lnewname
    addr A1,.Lproperty
    call1 .Lemit,N
.Lsamename:
    readi T,N,IFACES
    mask Z,T,64
    bz Z,.Lcheckfield
    readi T,N,LEVEL
    readi Z,SP,148
    be T,Z,.Lupdated
    realnum T
    invoke g_variant_new_double
    mv A5,R
    li A4,0
    li A3,0
    addr A2,.Lnewvalue
    addr A1,.Lproperty
    call1 .Lemit,N
    jump .Lupdated
.Lcheckfield:
    mask T,T,16
    bz T,.Lupdated
    readp A1,N,VALUE
    call1 strcmp,V
    sint R
    bz R,.Lsamevalue
    readi W,SP,136
    bz W,.Lnoerase
    call1 g_variant_new_string,V
    mv A5,R
    mv A4,W
    li A3,0
    addr A2,.Ldelete
    addr A1,.Ltextchanged
    call1 .Lemit,N
.Lnoerase:
    readi W,N,CHARS
    bz W,.Lsamevalue
    readp A0,N,VALUE
    invoke g_variant_new_string
    mv A5,R
    mv A4,W
    li A3,0
    addr A2,.Linsert
    addr A1,.Ltextchanged
    call1 .Lemit,N
.Lsamevalue:
    readi W,N,CURSOR
    readi T,SP,140
    be T,W,.Lsamecaret
    emitempty .Lmoved,W
.Lsamecaret:
    readi T,N,MARK
    readi Z,SP,144
    neq T,Z,.Lselchange
    readi Z,SP,140
    be W,Z,.Lupdated
.Lselchange:
    neq T,W,.Lselnotify
    readi T,SP,140
    readi Z,SP,144
    be T,Z,.Lupdated
.Lselnotify:
    li W,0
    emitempty .Lselectionchanged,W
.Lupdated:
    call1 g_free,U
    call1 g_free,V
    li R,1
    jump .Lupdateout
.Lupdatefail:
    li R,0
.Lupdateout:
finish aui_atspi_update
