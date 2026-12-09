/* Flat, visible semantic snapshots in traversal order. A custom element
 * never stores a source string or a callback context. Its bridge pointer
 * is detached before replacement, so delayed accessibility actions stop. */
#include "../abi.inc"
#include "ios.inc"
.equ VIEW, 0
.equ CALLBACK, 8
.equ CONTEXT, 16
.equ ARRAY, 24
.equ SLOTS, 32
.equ COUNT, 40
.equ FOCUS, 44
.equ BUSY, 48
.equ VOICE, 52
.equ FOCUS_ELEMENT, 56
.equ BYTES, 64
/* Staging records contain id/role/flags/action, a pixel rectangle and four
 * pointers. Name and value are cleared as soon as UIKit has copied them. */
.equ ELEMENT, 32
.equ NAME, 40
.equ VALUE, 48
.equ NATIVE, 56
.zerofill __DATA,__bss,Lelement_class,8,3
.zerofill __DATA,__bss,Loffset,8,3
.section __TEXT,__cstring,cstring_literals
Lstorage: .asciz "_auiSemanticState"
Lbytes: .asciz "[24C]"
Lbool: .asciz "B@:"
Lvoid: .asciz "v@:"
.text
.macro state dst, object
    adrp \dst, Loffset@PAGE
    ldr \dst, [\dst, Loffset@PAGEOFF]
    add \dst, \object, \dst
.endm
.macro trait name
    adrp x10, \name@GOTPAGE
    ldr x10, [x10, \name@GOTPAGEOFF]
    ldr x10, [x10]
    orr x2, x2, x10
.endm

Lclass:
    adrp x9, Lelement_class@PAGE
    ldr x0, [x9, Lelement_class@PAGEOFF]
    cbnz x0, 9f
    enter_ios
    get_class UIAccessibilityElement
    cbz x0, 8f
    literal x1, AuiAsmAccessibilityElementV1
    mov x2, 0
    bl _objc_allocateClassPair
    cbz x0, 8f
    mov x20, x0
    local_addr x1, Lstorage
    mov x2, 24
    mov w3, 3
    local_addr x4, Lbytes
    bl _class_addIvar
    cbz w0, Lbad_class
    method accessibilityActivate, Lactivate, Lbool, Lbad_class
    method accessibilityElementDidBecomeFocused, Lfocused, Lvoid, Lbad_class
    method accessibilityElementDidLoseFocus, Llost, Lvoid, Lbad_class
    mov x0, x20
    bl _objc_registerClassPair
    mov x0, x20
    local_addr x1, Lstorage
    bl _class_getInstanceVariable
    cbz x0, 8f
    bl _ivar_getOffset
    adrp x9, Loffset@PAGE
    str x0, [x9, Loffset@PAGEOFF]
    adrp x9, Lelement_class@PAGE
    str x20, [x9, Lelement_class@PAGEOFF]
    mov x0, x20
    b 8f
Lbad_class:
    mov x0, x20
    bl _objc_disposeClassPair
    mov x0, 0
8:  leave_ios
9:  ret

/* Each element's ivar contains bridge, id, action and flags. */
Lactivate:
    mov w1, 101
    b Ldispatch
Lfocused:
    mov w1, 102
    b Ldispatch
Llost:
    mov w1, 0
Ldispatch:
    state x9, x0
    ldr x10, [x9]
    cbz x10, Lskip
    ldr w11, [x10, BUSY]
    cbnz w11, Lskip
    ldp w11, w12, [x9, 8]
    cbz w1, Lclear_focus
    cmp w1, 102
    b.eq Lvoice
    ldr w13, [x9, 16]
    tbnz w13, 1, Lskip
    cmp w12, 0
    b.le Lskip
    b Lsend
Lvoice:
    ldr w13, [x10, VOICE]
    cmp w11, w13
    b.eq Lskip
    str w11, [x10, VOICE]
Lsend:
    ldr x13, [x10, CALLBACK]
    cbz x13, Lskip
    sub sp, sp, 48
    stp x29, x30, [sp, 32]
    add x29, sp, 32
    stp w1, wzr, [sp]
    stp wzr, w12, [sp, 8]
    str xzr, [sp, 16]
    ldr x0, [x10, CONTEXT]
    mov w1, w11
    mov x2, sp
    blr x13
    cmp w0, 0
    cset w0, ne
    ldp x29, x30, [sp, 32]
    add sp, sp, 48
    ret
Lclear_focus:
    ldr w12, [x10, VOICE]
    cmp w12, w11
    b.ne Lskip
    str wzr, [x10, VOICE]
Lskip:
    mov w0, 0
    ret

function aui_ios_access_create
    enter_ios
    mov x20, x1
    mov x21, x2
    check_main 8f
    message isAccessibilityElement
    tbnz w0, 0, 8f
    message accessibilityElements
    cbnz x0, 8f
    bl Lclass
    cbz x0, 8f
    mov w0, 1
    mov w1, BYTES
    bl _calloc
    cbz x0, 8f
    mov x22, x0
    mov x0, x19
    bl _objc_retain
    str x0, [x22, VIEW]
    stp x20, x21, [x22, CALLBACK]
    mov x0, x22
    b 9f
8:  mov x0, 0
9:  leave_ios
endfunc aui_ios_access_create

Lstring_value:
    enter_ios
    get_class NSString
    mov x20, x0
    select stringWithUTF8String:
    mov x0, x20
    mov x2, x19
    bl _objc_msgSend
    leave_ios

/* Revoke old element callbacks before setAccessibilityElements can
 * release a previous list. The bridge retains that list during staging. */
Ldetach:
    ldr x9, [x19, SLOTS]
    ldr w10, [x19, COUNT]
    cbz w10, 3f
1:  ldr x11, [x9, ELEMENT]
    cbz x11, 2f
    ldr x12, [x9, NATIVE]
    cbnz x12, 2f
    state x12, x11
    str xzr, [x12]
2:  add x9, x9, 64
    subs w10, w10, 1
    b.ne 1b
3:  ret

/* x19 bridge, x20 input, w21 count, w22 index, x23 staging base,
 * x24 ordered array, x25 slot, x26 current object. Temp 80..143 holds
 * only the public snapshot. 144 focus element, 152 scale, 160 focus id. */
function aui_ios_access_update
    enter_ios
    mov x20, x1
    mov w21, w2
    check_main Lfail
    ldr w9, [x19, BUSY]
    cbnz w9, Lfail
    tbnz w21, 31, Lfail
    cbz w21, 1f
    cbz x20, Lfail
1:  mov w9, 1
    str w9, [x19, BUSY]
    mov x23, 0
    str xzr, [sp, 144]
    str wzr, [sp, 160]
    ldr x26, [x19, VIEW]
    message contentScaleFactor, x26
    fcmp d0, 0.0
    b.le Labort
    str d0, [sp, 152]
    cbz w21, 2f
    mov w0, w21
    mov w1, 64
    bl _calloc
    cbz x0, Labort
    mov x23, x0
2:  get_class NSMutableArray
    mov x24, x0
    select arrayWithCapacity:
    mov x0, x24
    mov w2, w21
    bl _objc_msgSend
    cbz x0, Labort
    mov x24, x0
    mov w22, 0
Lcollect:
    cmp w22, w21
    b.hs Linstall
    add x25, x23, x22, lsl 6
    mov x0, x20
    add x1, sp, 80
    bl _aui_semantic_snapshot
    cbz w0, Labort
    ldr w9, [sp, 80]
    ldp w10, w11, [sp, 88]
    ldr w12, [sp, 128]
    stp w9, w10, [x25]
    stp w11, w12, [x25, 8]
    ldr x13, [x20, 64]
    mov x14, x23
1:  cmp x14, x25
    b.hs 2f
    ldr w15, [x14]
    cmp w15, w9
    b.eq Labort
    ldr x15, [x14, NATIVE]
    add x14, x14, 64
    cbz x13, 1b
    cmp x13, x15
    b.eq Labort
    b 1b
2:  tbnz w11, 4, Lnext
    ldr w9, [sp, 104]
    ldr w10, [sp, 108]
    cmp w9, 0
    b.le Labort
    cmp w10, 0
    b.le Labort
    ldp x9, x10, [sp, 96]
    stp x9, x10, [x25, 16]
    ldr x0, [sp, 112]
    cbz x0, Labort
    bl Lstring_value
    cbz x0, Labort
    str x0, [x25, NAME]
    ldr x26, [x20, 64]
    cbz x26, Lcustom
    ldr w9, [x25, 4]
    cmp w9, 2
    b.ne Labort
    message superview, x26
    ldr x9, [x19, VIEW]
    cmp x0, x9
    b.ne Labort
    ldr w9, [x25, 8]
    tbz w9, 0, 3f
    message isSecureTextEntry, x26
    tbz w0, 0, Labort
3:  ldr w9, [x25, 8]
    tbz w9, 1, 4f
    message isEditable, x26
    tbnz w0, 0, Labort
4:  str x26, [x25, NATIVE]
    b Lappend

Lcustom:
    ldr x0, [sp, 120]
    cbnz x0, Lconvert
    ldr w9, [x25, 8]
    tbnz w9, 0, Llookup
    ldr w9, [x25, 4]
    cmp w9, 4
    b.ne Llookup
    /* Progress is in thousandths. Prefer a supplied localized value. */
    ldr w9, [sp, 140]
    cmp w9, 1000
    b.hi Labort
    add w9, w9, 5
    mov w10, 10
    udiv w9, w9, w10
    add x0, sp, 144
    strb wzr, [x0, -1]!
    mov w11, '%'
    strb w11, [x0, -1]!
1:  udiv w11, w9, w10
    msub w12, w11, w10, w9
    add w12, w12, '0'
    strb w12, [x0, -1]!
    mov w9, w11
    cbnz w9, 1b
Lconvert:
    bl Lstring_value
    cbz x0, Labort
    str x0, [x25, VALUE]
Llookup:
    ldr x9, [x19, SLOTS]
    ldr w10, [x19, COUNT]
    ldr w11, [x25]
1:  cbz w10, Lnew
    ldr w12, [x9]
    cmp w12, w11
    b.eq 2f
    add x9, x9, 64
    sub w10, w10, 1
    b 1b
2:  ldr x12, [x9, NATIVE]
    cbnz x12, Lnew
    ldr x26, [x9, ELEMENT]
    cbnz x26, Lappend
Lnew:
    adrp x26, Lelement_class@PAGE
    ldr x26, [x26, Lelement_class@PAGEOFF]
    message alloc, x26
    cbz x0, Labort
    mov x26, x0
    select initWithAccessibilityContainer:
    mov x0, x26
    ldr x2, [x19, VIEW]
    bl _objc_msgSend
    cbz x0, Labort
    mov x26, x0
    select addObject:
    mov x0, x24
    mov x2, x26
    bl _objc_msgSend
    mov x0, x26
    bl _objc_release
    b Lfocus
Lappend:
    select addObject:
    mov x0, x24
    mov x2, x26
    bl _objc_msgSend
Lfocus:
    str x26, [x25, ELEMENT]
    ldr w9, [x25, 8]
    tbz w9, 2, Lnext
    ldr w10, [sp, 160]
    cbnz w10, Labort
    ldr w10, [x25]
    str w10, [sp, 160]
    str x26, [sp, 144]
Lnext:
    add x20, x20, 72
    add w22, w22, 1
    b Lcollect

Linstall:
    /* An element removed while focused need not receive a loss callback.
     * Keep VoiceOver's last ID only across a stable custom element. */
    ldr w9, [x19, VOICE]
    cbz w9, 3f
    mov x10, x23
    mov w11, w21
1:  cbz w11, 2f
    ldr w12, [x10]
    cmp w12, w9
    b.eq 4f
    add x10, x10, 64
    sub w11, w11, 1
    b 1b
4:  ldr x12, [x10, NATIVE]
    cbnz x12, 2f
    ldr x12, [x10, ELEMENT]
    cbnz x12, 3f
2:  str wzr, [x19, VOICE]
3:
    bl Ldetach
    mov w22, 0
Lconfigure:
    cmp w22, w21
    b.hs Lpublish
    add x25, x23, x22, lsl 6
    add w22, w22, 1
    ldr x26, [x25, ELEMENT]
    cbz x26, Lconfigure
    select setAccessibilityLabel:
    mov x0, x26
    ldr x2, [x25, NAME]
    bl _objc_msgSend
    str xzr, [x25, NAME]
    ldr x9, [x25, NATIVE]
    cbnz x9, Lconfigure
    state x9, x26
    str x19, [x9]
    ldr w10, [x25]
    ldp w11, w12, [x25, 8]
    stp w10, w12, [x9, 8]
    str w11, [x9, 16]
    select setIsAccessibilityElement:
    mov x0, x26
    mov w2, 1
    bl _objc_msgSend
    select setAccessibilityValue:
    mov x0, x26
    ldr x2, [x25, VALUE]
    bl _objc_msgSend
    str xzr, [x25, VALUE]
    select setAccessibilityFrameInContainerSpace:
    ldr d4, [sp, 152]
    ldp w9, w10, [x25, 16]
    ldp w11, w12, [x25, 24]
    scvtf d0, w9
    scvtf d1, w10
    scvtf d2, w11
    scvtf d3, w12
    fdiv d0, d0, d4
    fdiv d1, d1, d4
    fdiv d2, d2, d4
    fdiv d3, d3, d4
    mov x0, x26
    bl _objc_msgSend
    select setAccessibilityTraits:
    mov x2, 0
    ldr w9, [x25, 4]
    cmp w9, 4
    b.eq 1f
    cmp w9, 1
    b.eq 2f
    cmp w9, 3
    b.eq 2f
    cmp w9, 5
    b.eq 2f
    ldr w10, [x25, 12]
    cmp w10, 0
    b.gt 2f
    b 3f
1:  trait _UIAccessibilityTraitUpdatesFrequently
    b 3f
2:  trait _UIAccessibilityTraitButton
    b 4f
3:  trait _UIAccessibilityTraitStaticText
4:  ldr w9, [x25, 8]
    tbz w9, 3, 5f
    trait _UIAccessibilityTraitSelected
5:  tbz w9, 1, 6f
    trait _UIAccessibilityTraitNotEnabled
6:  mov x0, x26
    bl _objc_msgSend
    b Lconfigure

Lpublish:
    ldr x0, [x19, SLOTS]
    bl _free
    str x23, [x19, SLOTS]
    str w21, [x19, COUNT]
    mov x0, x24
    bl _objc_retain
    ldr x20, [x19, ARRAY]
    str x24, [x19, ARRAY]
    select setAccessibilityElements:
    ldr x0, [x19, VIEW]
    mov x2, x24
    bl _objc_msgSend
    mov x0, x20
    bl _objc_release
    str wzr, [x19, BUSY]
    ldr w9, [sp, 160]
    ldr w10, [x19, FOCUS]
    str w9, [x19, FOCUS]
    ldr x1, [sp, 144]
    ldr x11, [x19, FOCUS_ELEMENT]
    str x1, [x19, FOCUS_ELEMENT]
    cbz w9, Lok
    cmp w9, w10
    ccmp x1, x11, 0, eq
    b.eq Lok
    ldr w10, [x19, VOICE]
    cmp w9, w10
    b.eq Lok
    adrp x0, _UIAccessibilityLayoutChangedNotification@GOTPAGE
    ldr x0, [x0, _UIAccessibilityLayoutChangedNotification@GOTPAGEOFF]
    ldr w0, [x0]
    bl _UIAccessibilityPostNotification
Lok:
    mov w0, 1
    b Ldone
Labort:
    mov x0, x23
    bl _free
    str wzr, [x19, BUSY]
Lfail:
    mov w0, 0
Ldone:
    leave_ios
endfunc aui_ios_access_update

function aui_ios_access_destroy
    enter_ios
    check_main 9f
    ldr w9, [x19, BUSY]
    cbnz w9, 9f
    mov w9, 1
    str w9, [x19, BUSY]
    bl Ldetach
    select setAccessibilityElements:
    ldr x0, [x19, VIEW]
    mov x2, 0
    bl _objc_msgSend
    ldr x0, [x19, ARRAY]
    bl _objc_release
    ldr x0, [x19, VIEW]
    bl _objc_release
    ldr x0, [x19, SLOTS]
    bl _free
    mov x0, x19
    bl _free
9:  leave_ios
endfunc aui_ios_access_destroy
