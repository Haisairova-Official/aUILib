.section .data.rel.ro.local,"aw",%progbits
.p2align 3
.Lvtable:
    .quad .Lmethod, .Lget, .Lset
    .zero 64
.section .rodata
.p2align 2
.Lroles:
    .long 75,43,79,62,42,33,31,32,29
    .long 3,13,53,13,69,13,5,13,5
.Lroletext:
    .asciz "application"
    .asciz "push button"
    .asciz "entry"
    .asciz "toggle button"
    .asciz "progress bar"
    .asciz "menu"
    .asciz "list"
    .asciz "list item"
    .asciz "label"
.Lpassword: .asciz "password text"
.Linterfaceset:
    .long 1,.Laccessible-.
    .long 2,.Lapp-.
    .long 4,.Lcomponent-.
    .long 8,.Laction-.
    .long 16,.Ltext-.
    .long 32,.Leditable-.
    .long 64,.Lvalue-.
    .long 0
/* These strings have no layout dependency; keep the role list above intact. */
#if defined(__x86_64__)
.section .rodata.str1.1,"aMS",%progbits,1
#endif
.Laccessible: .asciz "org.a11y.atspi.Accessible"
.Lapp: .asciz "org.a11y.atspi.Application"
.Lcomponent: .asciz "org.a11y.atspi.Component"
.Laction: .asciz "org.a11y.atspi.Action"
.Ltext: .asciz "org.a11y.atspi.Text"
.Leditable: .asciz "org.a11y.atspi.EditableText"
.Lvalue: .asciz "org.a11y.atspi.Value"
.Lobject: .asciz "org.a11y.atspi.Event.Object"
.Lregistry: .asciz "org.a11y.atspi.Registry"
.Lsocket: .asciz "org.a11y.atspi.Socket"
.Lembed: .asciz "Embed"
.La11y: .asciz "org.a11y.Bus"
.La11ypath: .asciz "/org/a11y/bus"
.Lgetaddr: .asciz "GetAddress"
.Lroot: .asciz "/org/a11y/atspi/accessible/root"
.Lpath: .asciz "/org/a11y/atspi/accessible/%d"
.Lnull: .asciz "/org/a11y/atspi/null"
.Lempty: .asciz ""
.Lclick: .asciz "click"
.Llocale: .asciz "C"
.Laui: .asciz "aUILib"
.Lversion: .asciz "1.0"
.Latversion: .asciz "2.1"
.Ls: .asciz "s"
.Lu: .asciz "u"
.Lref: .asciz "(so)"
.Lfref: .asciz "((so))"
.Lfstr: .asciz "(s)"
.Lborrow: .asciz "(&s)"
.Lfbool: .asciz "(b)"
.Lfu: .asciz "(u)"
.Lfi: .asciz "(i)"
.Lfii: .asciz "(ii)"
.Lfiu: .asciz "(iu)"
.Lfib: .asciz "(ib)"
.Lfattrrun: .asciz "(a{ss}ii)"
.Lfiii: .asciz "(iii)"
.Lfsii: .asciz "(sii)"
.Lwords: .asciz "(?<=\\s)(?=\\S)"
.Lsentences: .asciz "(?<=[.!?。！？])(?=\\S)|(?<=[.!?。！？]\\s)(?=\\S)"
.Llines: .asciz "(?<=\\n)"
.Lfisi: .asciz "(i&si)"
.Lfextent: .asciz "((iiii))"
.Lfau: .asciz "(@au)"
.Lrefs: .asciz "a(so)"
.Lfrefs: .asciz "(a(so))"
.Las: .asciz "as"
.Lfas: .asciz "(as)"
.Lfattrs: .asciz "(a{ss})"
.Lfrelations: .asciz "(a(ua(so)))"
.Lactions: .asciz "a(sss)"
.Ltriple: .asciz "(sss)"
.Lfactions: .asciz "(a(sss))"
.Lstate: .asciz "StateChanged"
.Lproperty: .asciz "PropertyChange"
.Lfocused: .asciz "focused"
.Lchecked: .asciz "checked"
.Lshowing: .asciz "showing"
.Lenabled: .asciz "enabled"
.Lnewvalue: .asciz "accessible-value"
.Lnewname: .asciz "accessible-name"
.Ltextchanged: .asciz "TextChanged"
.Lselectionchanged: .asciz "TextSelectionChanged"
.Lmoved: .asciz "TextCaretMoved"
.Linsert: .asciz "insert"
.Ldelete: .asciz "delete"
.Lsignal: .asciz "(siiva{sv})"
.Lerror: .asciz "org.freedesktop.DBus.Error.InvalidArgs"
.Lbadarg: .asciz "Invalid AT-SPI index or range"

/* GDBus validates all incoming signatures against this static XML. Only
 * interfaces appropriate to a node are registered on its object path. */
.macro prop key,type
    .ascii "<property name='\key\()' type='\type\()' access='read'/>"
.endm
.macro meth key,type
    .ascii "<method name='\key\()'><arg direction='out' type='\type\()'/></method>"
.endm
.macro one key,input,type
    .ascii "<method name='\key\()'><arg type='\input\()'/><arg direction='out' type='\type\()'/></method>"
.endm
.macro two key,a,b,type
    .ascii "<method name='\key\()'><arg type='\a\()'/><arg type='\b\()'/><arg direction='out' type='\type\()'/></method>"
.endm
.Lxml:
    .ascii "<node><interface name='org.a11y.atspi.Accessible'>"
    prop version,u
    prop Name,s
    prop Description,s
    prop Parent,(so)
    prop ChildCount,i
    prop Locale,s
    prop AccessibleId,s
    prop HelpText,s
    one GetChildAtIndex,i,(so)
    meth GetChildren,a(so)
    meth GetIndexInParent,i
    meth GetRelationSet,a(ua(so))
    meth GetRole,u
    meth GetRoleName,s
    meth GetLocalizedRoleName,s
    meth GetState,au
    meth GetAttributes,a{ss}
    meth GetApplication,(so)
    meth GetInterfaces,as
    .ascii "</interface><interface name='org.a11y.atspi.Application'>"
    prop ToolkitName,s
    prop Version,s
    prop ToolkitVersion,s
    prop AtspiVersion,s
    prop InterfaceVersion,u
    .ascii "<property name='Id' type='i' access='readwrite'/>"
    one GetLocale,u,s
    meth GetApplicationBusAddress,s
    .ascii "</interface><interface name='org.a11y.atspi.Component'>"
    prop version,u
    one GetExtents,u,(iiii)
    .ascii "<method name='GetPosition'><arg type='u'/><arg direction='out' type='i'/><arg direction='out' type='i'/></method>"
    .ascii "<method name='GetSize'><arg direction='out' type='i'/><arg direction='out' type='i'/></method>"
    meth GrabFocus,b
    .ascii "</interface><interface name='org.a11y.atspi.Action'>"
    prop version,u
    prop NActions,i
    one GetDescription,i,s
    one GetName,i,s
    one GetLocalizedName,i,s
    one GetKeyBinding,i,s
    meth GetActions,a(sss)
    one DoAction,i,b
    .ascii "</interface><interface name='org.a11y.atspi.Text'>"
    prop version,u
    prop CharacterCount,i
    prop CaretOffset,i
    two GetText,i,i,s
    .ascii "<method name='GetAttributeRun'><arg type='i'/><arg type='b'/><arg direction='out' type='a{ss}'/><arg direction='out' type='i'/><arg direction='out' type='i'/></method>"
    .ascii "<method name='GetStringAtOffset'><arg type='i'/><arg type='u'/><arg direction='out' type='s'/><arg direction='out' type='i'/><arg direction='out' type='i'/></method>"
    one SetCaretOffset,i,b
    one GetCharacterAtOffset,i,i
    meth GetNSelections,i
    .ascii "<method name='GetSelection'><arg type='i'/><arg direction='out' type='i'/><arg direction='out' type='i'/></method>"
    two AddSelection,i,i,b
    one RemoveSelection,i,b
    .ascii "<method name='SetSelection'><arg type='i'/><arg type='i'/><arg type='i'/><arg direction='out' type='b'/></method>"
    .ascii "</interface><interface name='org.a11y.atspi.EditableText'>"
    prop version,u
    one SetTextContents,s,b
    two DeleteText,i,i,b
    .ascii "<method name='InsertText'><arg type='i'/><arg type='s'/><arg type='i'/><arg direction='out' type='b'/></method>"
    .ascii "</interface><interface name='org.a11y.atspi.Value'>"
    prop version,u
    prop MinimumValue,d
    prop MaximumValue,d
    prop MinimumIncrement,d
    prop CurrentValue,d
    prop Text,s
    .asciz "</interface></node>"
