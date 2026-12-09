/* GDBus property vtable. Introspection enforces property names and types. */
proc .Lget
    in7 N
    mv U,A4
    readp B,N,BRIDGE
    same Name,.Lgname
    same Parent,.Lgparent
    same ChildCount,.Lgcount
    same version,.Lgversion
    same InterfaceVersion,.Lgversion
    same Locale,.Lglocale
    same AccessibleId,.Lgid
    same Id,.Lgappid
    same ToolkitName,.Lgtoolkit
    same Version,.Lgtoolversion
    same ToolkitVersion,.Lgtoolversion
    same AtspiVersion,.Lgatversion
    same NActions,.Lgoneaction
    same CharacterCount,.Lgchars
    same CaretOffset,.Lgcaret
    same MinimumValue,.Lgmin
    same MaximumValue,.Lgmax
    same CurrentValue,.Lglevel
    same MinimumIncrement,.Lgincrement
    same Text,.Lgvalue
    addr A0,.Lempty
    jump .Lgstring
.Lgname:
    readp A0,N,NAME
    jump .Lgstring
.Lgvalue:
    readp A0,N,VALUE
    jump .Lgstring
.Lgid:
    readp A0,N,PATH
    jump .Lgstring
.Lglocale:
    addr A0,.Llocale
    jump .Lgstring
.Lgtoolkit:
    addr A0,.Laui
    jump .Lgstring
.Lgtoolversion:
    addr A0,.Lversion
    jump .Lgstring
.Lgatversion:
    addr A0,.Latversion
.Lgstring:
    invoke g_variant_new_string
    jump .Lgout
.Lgversion:
    li A0,1
    invoke g_variant_new_uint32
    jump .Lgout
.Lgcount:
    readi A0,N,COUNT
    jump .Lgint
.Lgappid:
    readi A0,B,APPID
    jump .Lgint
.Lgoneaction:
    li A0,1
    jump .Lgint
.Lgchars:
    readi A0,N,CHARS
    jump .Lgint
.Lgcaret:
    readi A0,N,CURSOR
.Lgint:
    invoke g_variant_new_int32
    jump .Lgout
.Lgmin:
    li T,0
    jump .Lgdouble
.Lgmax:
    li T,1000
    jump .Lgdouble
.Lgincrement:
    li T,1
    jump .Lgdouble
.Lglevel:
    readi T,N,LEVEL
.Lgdouble:
    realnum T
    invoke g_variant_new_double
    jump .Lgout
.Lgparent:
    readp T,N,UP
    bz T,.Lgdesktop
    readp A1,B,BUS
    readp A2,T,PATH
    jump .Lgpair
.Lgdesktop:
    readp A1,B,DESKTOP
    readp A2,B,REGPATH
.Lgpair:
    addr A0,.Lref
    invoke g_variant_new
.Lgout:
finish .Lget

/* Application.Id is the only writable property. */
proc .Lset
    in78 T,N
    readp B,N,BRIDGE
    call1 g_variant_get_int32,A5
    writei R,B,APPID
    li R,1
finish .Lset

/* U method name, V tuple of parameters, W invocation. The callback message
 * lives at sp+64; sp+96..120 is parsing scratch and sp+128 an owned insert. */
proc .Lmethod
    in78 W,N
    mv U,A4
    mv V,A5
    readp B,N,BRIDGE
    same GetRole,.Lmrole
    same GetState,.Lmstate
    same GetChildren,.Lmchildren
    same GetChildAtIndex,.Lmchild
    same GetApplication,.Lmapp
    same GetInterfaces,.Lmifaces
    same GetIndexInParent,.Lmindex
    same GetRoleName,.Lmrolename
    same GetLocalizedRoleName,.Lmrolename
    same GetAttributes,.Lmattrs
    same GetRelationSet,.Lmrelations
    same GetLocale,.Lmlocale
    same GetApplicationBusAddress,.Lmempty
    same GetExtents,.Lmextents
    same GetPosition,.Lmposition
    same GetSize,.Lmsize
    same GetActions,.Lmactions
    same GetName,.Lmclick
    same GetLocalizedName,.Lmclick
    same GetDescription,.Lmempty
    same GetKeyBinding,.Lmempty
    same GetText,.Lmtext
    same GetAttributeRun,.Lmattrrun
    same GetStringAtOffset,.Lmstring
    same GetCharacterAtOffset,.Lmcharacter
    same GetNSelections,.Lmselections
    same GetSelection,.Lmselection
    zero SP,64
    zero SP,72
    zero SP,80
    zero SP,128
    readi T,N,SEMFLAGS
    mask Z,T,2
    bnz Z,.Lmreject
    mask Z,T,16
    bnz Z,.Lmreject
    readp T,B,CALLBACK
    bz T,.Lmreject
    same GrabFocus,.Lmfocus
    same DoAction,.Lmdo
    same SetTextContents,.Lmsettext
    same SetCaretOffset,.Lmsetcaret
    same SetSelection,.Lmsetsel
    same RemoveSelection,.Lmremovesel
    same AddSelection,.Lmaddsel
    same InsertText,.Lminsert
    same DeleteText,.Lmdelete
    jump .Lmerror
.Lmrole:
    readi A1,N,KIND
    addr A0,.Lfu
    jump .Lmvariant
.Lmindex:
    readi A1,N,INDEX
    jump .Lmint
.Lmapp:
    readp A1,B,BUS
    addr A2,.Lroot
    jump .Lmref
.Lmchild:
    addr A1,.Lfi
    plus A2,SP,96
    call1 g_variant_get,V
    readi T,SP,96
    readp Y,N,FIRST
.Lmchloop:
    bz Y,.Lmnoref
    readi Z,Y,INDEX
    be T,Z,.Lmchfound
    readp Y,Y,NEXT
    jump .Lmchloop
.Lmchfound:
    readp A1,B,BUS
    readp A2,Y,PATH
    jump .Lmref
.Lmnoref:
    addr A1,.Lempty
    addr A2,.Lnull
.Lmref:
    addr A0,.Lfref
    jump .Lmvariant
.Lmchildren:
    addr A0,.Lrefs
    invoke g_variant_builder_new
    mv U,R
    readp Y,N,FIRST
.Lmchildrenloop:
    bz Y,.Lmchildrenend
    addr A1,.Lref
    readp A2,B,BUS
    readp A3,Y,PATH
    call1 g_variant_builder_add,U
    readp Y,Y,NEXT
    jump .Lmchildrenloop
.Lmchildrenend:
    addr A0,.Lfrefs
    jump .Lmbuilder
.Lmifaces:
    addr A0,.Las
    invoke g_variant_builder_new
    mv U,R
    mv A1,U
    call1 .Linterfaces,N
    addr A0,.Lfas
    jump .Lmbuilder
.Lmactions:
    addr A0,.Lactions
    invoke g_variant_builder_new
    mv U,R
    addr A1,.Ltriple
    addr A2,.Lclick
    addr A3,.Lempty
    addr A4,.Lempty
    call1 g_variant_builder_add,U
    addr A0,.Lfactions
.Lmbuilder:
    mv A1,U
    invoke g_variant_new
    mv Y,R
    call1 g_variant_builder_unref,U
    mv R,Y
    jump .Lmreturn
.Lmrolename:
    readi T,N,KIND
    li Z,40
    be T,Z,.Lmpass
    readi Y,N,ROLE
    addr U,.Lroletext
.Lmrolescan:
    bz Y,.Lmrolefound
    call1 strlen,U
    sum U,U,R
    plus U,U,1
    plus Y,Y,-1
    jump .Lmrolescan
.Lmrolefound:
    mv A1,U
    jump .Lmstr
.Lmpass:
    addr A1,.Lpassword
    jump .Lmstr
.Lmattrs:
    li A1,0
    addr A0,.Lfattrs
    jump .Lmvariant
.Lmrelations:
    li A1,0
    addr A0,.Lfrelations
    jump .Lmvariant
.Lmlocale:
    addr A1,.Llocale
    jump .Lmstr
.Lmempty:
    addr A1,.Lempty
    jump .Lmstr
.Lmclick:
    addr A1,.Lclick
    jump .Lmstr
.Lmstate:
    readi U,N,SEMFLAGS
    li Y,0
    mask T,U,16
    bnz T,.Lmhidden
    bits Y,0x40000000
    bits Y,0x02000000
.Lmhidden:
    mask T,U,2
    bnz T,.Lmdisabled
    bits Y,0x100
    bits Y,0x01000000
.Lmdisabled:
    readi T,N,IFACES
    mask Z,T,8
    bnz Z,.Lmfocusable
    readi T,N,ROLE
    li Z,2
    neq T,Z,.Lmunfocusable
    bits Y,0x04000000
    readi T,N,IFACES
    mask Z,T,32
    bz Z,.Lmfocusable
    bits Y,0x80
.Lmfocusable:
    bits Y,0x800
.Lmunfocusable:
    mask T,U,4
    bz T,.Lmunfocused
    bits Y,0x1000
.Lmunfocused:
    mask T,U,8
    bz T,.Lmunchecked
    bits Y,16
.Lmunchecked:
    writep Y,SP,96
    addr A0,.Lu
    plus A1,SP,96
    li A2,2
    li A3,4
    invoke g_variant_new_fixed_array
    mv A1,R
    addr A0,.Lfau
    jump .Lmvariant
.Lmextents:
    li Y,1
    jump .Lmcoords
.Lmposition:
    li Y,0
.Lmcoords:
    addr A1,.Lfu
    plus A2,SP,96
    call1 g_variant_get,V
    readi A1,N,16
    readi A2,N,20
    readi T,SP,96
    li Z,2
    neq T,Z,.Lmcoordok
    readp T,N,UP
    readi Z,T,16
    diff A1,A1,Z
    readi Z,T,20
    diff A2,A2,Z
.Lmcoordok:
    bz Y,.Lmpair
    readi A3,N,24
    readi A4,N,28
    addr A0,.Lfextent
    jump .Lmvariant
.Lmsize:
    readi A1,N,24
    readi A2,N,28
    jump .Lmpair

.macro get_i
    addr A1,.Lfi
    plus A2,SP,96
    call1 g_variant_get,V
    readi Y,SP,96
.endm
.macro get_ii
    addr A1,.Lfii
    plus A2,SP,96
    plus A3,SP,100
    call1 g_variant_get,V
    readi Y,SP,96
    readi U,SP,100
.endm
.macro rangecheck fail
    li Z,0
    less Y,Z,\fail
    less U,Z,\fail
    readi T,N,CHARS
    less T,Y,\fail
    less T,U,\fail
.endm
/* Plain semantic text has one run and supplies no style attributes, even
 * with includeDefaults. Accept the caret at EOF (including an empty field). */
.Lmattrrun:
    addr A1,.Lfib
    plus A2,SP,96
    plus A3,SP,100
    call1 g_variant_get,V
    readi T,SP,96
    li A2,0
    readi A3,N,CHARS
    less T,A2,.Lmerror
    less A3,T,.Lmerror
    li A1,0
    addr A0,.Lfattrrun
    jump .Lmvariant
.Lmtext:
    get_ii
    li Z,-1
    neq U,Z,.Lmtextbounds
    readi U,N,CHARS
.Lmtextbounds:
    rangecheck .Lmerror
    less U,Y,.Lmerror
    li V,0
    jump .Lmsubstring
/* AuiSemantic supplies one plain string, without a renderer or a break
 * iterator. Keep whitespace with the preceding word. Use explicit newlines
 * for line/paragraph reads, and Western/CJK punctuation for sentences. */
.Lmstring:
    addr A1,.Lfiu
    plus A2,SP,96
    plus A3,SP,100
    call1 g_variant_get,V
    readi Y,SP,96
    readi T,SP,100
    li Z,0
    less Y,Z,.Lmerror
    less T,Z,.Lmerror
    li Z,4
    less Z,T,.Lmerror
    readi U,N,CHARS
    less U,Y,.Lmerror
    li V,1
    be Y,U,.Lmsubstring
    bz T,.Lmcharstring
    addr A0,.Lwords
    li Z,1
    be T,Z,.Lmsplit
    addr A0,.Lsentences
    li Z,2
    be T,Z,.Lmsplit
    addr A0,.Llines
.Lmsplit:
    readp A1,N,VALUE
    li A2,0
    li A3,0
    invoke g_regex_split_simple
    bz R,.Lmerror
    writep R,SP,104
    zero SP,112
    mv V,R
    li U,0
.Lmtoken:
    readp A0,V
    bz A0,.Lmtokenend
    writep U,SP,112
    li A1,-1
    invoke g_utf8_strlen
    sum U,U,R
    less Y,U,.Lmtokenend
    plus V,V,8
    jump .Lmtoken
.Lmtokenend:
    readp A0,SP,104
    invoke g_strfreev
    readp Y,SP,112
    jump .Lmsubstring
.Lmcharstring:
    plus U,Y,1
.Lmsubstring:
    readp A0,N,VALUE
    mv A1,Y
    mv A2,U
    invoke g_utf8_substring
    mv A2,Y
    mv A3,U
    mv Y,R
    addr A0,.Lfsii
    bnz V,.Lmsubreturn
    addr A0,.Lfstr
.Lmsubreturn:
    mv A1,Y
    invoke g_variant_new
    mv U,R
    call1 g_free,Y
    mv R,U
    jump .Lmreturn
.Lmcharacter:
    get_i
    li Z,0
    less Y,Z,.Lmerror
    readi T,N,CHARS
    be Y,T,.Lmerror
    less T,Y,.Lmerror
    readp A0,N,VALUE
    mv A1,Y
    invoke g_utf8_offset_to_pointer
    call1 g_utf8_get_char,R
    mv A1,R
    jump .Lmint
.Lmselections:
    readi T,N,CURSOR
    readi Z,N,MARK
    li A1,0
    be T,Z,.Lmint
    li A1,1
    jump .Lmint
.Lmselection:
    get_i
    bnz Y,.Lmerror
    readi A1,N,MARK
    readi A2,N,CURSOR
    less A1,A2,.Lmpair
    mv T,A1
    mv A1,A2
    mv A2,T
    jump .Lmpair
.Lmfocus:
    readi T,N,IFACES
    mask T,T,8
    bnz T,.Lmfocok
    readi T,N,ROLE
    li Z,2
    neq T,Z,.Lmreject
.Lmfocok:
    stnum 101,SP,64
    jump .Lmcallback
.Lmdo:
    get_i
    bnz Y,.Lmreject
    stnum 102,SP,64
    jump .Lmcallback
.Lmsettext:
    addr A1,.Lborrow
    plus A2,SP,80
    call1 g_variant_get,V
    stnum 103,SP,64
    jump .Lmcallback
.Lmsetcaret:
    get_i
    mv U,Y
    jump .Lmsel
.Lmremovesel:
    get_i
    bnz Y,.Lmreject
    readi Y,N,CURSOR
    mv U,Y
    jump .Lmsel
.Lmsetsel:
    addr A1,.Lfiii
    plus A2,SP,96
    plus A3,SP,100
    plus A4,SP,104
    call1 g_variant_get,V
    readi T,SP,96
    bnz T,.Lmreject
    readi Y,SP,100
    readi U,SP,104
    jump .Lmsel
.Lmaddsel:
    get_ii
.Lmsel:
    stnum 104,SP,64
    jump .Lmrange
.Lmdelete:
    get_ii
    less U,Y,.Lmreject
    stnum 106,SP,64
    jump .Lmrange
.Lminsert:
    addr A1,.Lfisi
    plus A2,SP,96
    plus A3,SP,104
    plus A4,SP,112
    call1 g_variant_get,V
    readi Y,SP,96
    mv U,Y
    rangecheck .Lmreject
    readp A0,SP,104
    invoke strlen
    readi T,SP,112
    li Z,-1
    less T,Z,.Lmreject
    be T,Z,.Lmfullinsert
    less R,T,.Lmfullinsert
    mv R,T
.Lmfullinsert:
    mv A1,R
    readp A0,SP,104
    invoke g_strndup
    writep R,SP,128
    writep R,SP,80
    li A1,-1
    li A2,0
    call1 g_utf8_validate,R
    bz R,.Lmreject
    stnum 105,SP,64
.Lmrange:
    rangecheck .Lmreject
    readp A0,N,VALUE
    mv A1,Y
    invoke g_utf8_offset_to_pointer
    readp Z,N,VALUE
    diff T,R,Z
    writei T,SP,68
    readp A0,N,VALUE
    mv A1,U
    invoke g_utf8_offset_to_pointer
    readp Z,N,VALUE
    diff T,R,Z
    writei T,SP,72
.Lmcallback:
    readi T,N,ACTION
    writei T,SP,76
    readp A0,B,DATA
    readi A1,N,ID
    plus A2,SP,64
    readp T,B,CALLBACK
    callback T
    sint R
    mv U,R
    jump .Lmbool
.Lmreject:
    li U,0
.Lmbool:
    readp T,SP,128
    ifcall g_free,T
    mv A1,U
    addr A0,.Lfbool
    jump .Lmvariant
.Lmpair:
    addr A0,.Lfii
    jump .Lmvariant
.Lmint:
    addr A0,.Lfi
    jump .Lmvariant
.Lmstr:
    addr A0,.Lfstr
.Lmvariant:
    invoke g_variant_new
.Lmreturn:
    mv A1,R
    call1 g_dbus_method_invocation_return_value,W
    jump .Lmout
.Lmerror:
    addr A1,.Lerror
    addr A2,.Lbadarg
    call1 g_dbus_method_invocation_return_dbus_error,W
.Lmout:
finish .Lmethod
