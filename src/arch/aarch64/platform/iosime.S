/* Optional native UITextInput. UITextView is the document owner. UIKit
 * handles range editing, undo, menu actions, marked text and candidate
 * placement. Deferred callbacks read one complete snapshot per run-loop
 * turn instead of appending text from multiple delegate methods. */
#include "../abi.inc"
#include "ios.inc"
.zerofill __DATA,__bss,Ltext_class,8,3
.section __TEXT,__cstring,cstring_literals
Lmarked_type: .asciz "v@:@{_NSRange=QQ}"
Lnone: .asciz "v@:"
Lone: .asciz "v@:@"
.text

/* Register the native subclass and install the delegate on the canvas
 * only when a host actually creates a text field. */
Lclass:
    adrp x9, Ltext_class@PAGE
    ldr x9, [x9, Ltext_class@PAGEOFF]
    cbnz x9, 9f
    enter_ios
    get_class UITextView
    cbz x0, Lclass_fail
    literal x1, AuiAsmTextViewV1
    mov x2, 0
    bl _objc_allocateClassPair
    cbz x0, Lclass_fail
    mov x20, x0
    mov x21, x0
    method setMarkedText:selectedRange:, Lmark, Lmarked_type, Ldispose
    method unmarkText, Lunmark, Lnone, Ldispose
    method auiReport:, Lreport, Lone, Ldispose
    mov x0, x19
    bl _object_getClass
    mov x20, x0
    method textViewDidChange:, Lchanged, Lone, Ldispose
    method textViewDidChangeSelection:, Lchanged, Lone, Ldispose
    mov x0, x21
    bl _objc_registerClassPair
    adrp x9, Ltext_class@PAGE
    str x21, [x9, Ltext_class@PAGEOFF]
    mov x0, x21
    b 8f
Ldispose:
    mov x0, x21
    bl _objc_disposeClassPair
Lclass_fail:
    mov x0, 0
8:  leave_ios
9:  mov x0, x9
    ret

/* Forward the real Objective-C method with NSRange in two integer lanes.
 * unmarkText has no arguments and uses the same super dispatch. */
Lunmark:
    mov x2, 0
    mov x3, 0
    mov x4, 0
Lmark:
    enter_ios
    mov x20, x1
    mov x21, x2
    mov x22, x3
    mov x23, x4
    get_class UITextView
    stp x19, x0, [sp, 80]
    add x0, sp, 80
    mov x1, x20
    mov x2, x21
    mov x3, x22
    mov x4, x23
    bl _objc_msgSendSuper
    b Lschedule
Lchanged:
    mov x0, x2
    enter_ios
Lschedule:
    select auiReport:
    mov x20, x1
    get_class NSObject
    mov x21, x0
    select cancelPreviousPerformRequestsWithTarget:selector:object:
    mov x0, x21
    mov x2, x19
    mov x3, x20
    mov x4, 0
    bl _objc_msgSend
    select performSelector:withObject:afterDelay:
    mov x0, x19
    mov x2, x20
    mov x3, 0
    fmov d0, xzr
    bl _objc_msgSend
    leave_ios
Lreport:
    enter_ios
    message superview
    cbz x0, 9f
    mov x20, x0
    message delegate
    cmp x0, x20
    b.ne 9f
    mov w1, 9
    mov x2, x19
    bl _aui_ios_emit
9:  leave_ios

/* Place the native text view using exactly the canvas' point scale. */
Lframe:
    stp x29, x30, [sp, -32]!
    mov x29, sp
    cbz x20, 8f
    cbz x21, 8f
    ldp w9, w10, [x20, 8]
    cmp w9, 0
    b.le 8f
    cmp w10, 0
    b.le 8f
    message contentScaleFactor, x21
    fcmp d0, 0.0
    b.le 8f
    str d0, [sp, 16]
    select setFrame:
    ldr d4, [sp, 16]
    ldp w9, w10, [x20]
    ldp w11, w12, [x20, 8]
    scvtf d0, w9
    scvtf d1, w10
    scvtf d2, w11
    scvtf d3, w12
    fdiv d0, d0, d4
    fdiv d1, d1, d4
    fdiv d2, d2, d4
    fdiv d3, d3, d4
    mov x0, x19
    bl _objc_msgSend
    mov w0, 1
    b 9f
8:  mov w0, 0
9:  ldp x29, x30, [sp], 32
    ret

function aui_ios_text_create
    enter_ios
    mov x20, x1
    check_main 8f
    cbz x20, 8f
    mov x21, x19
    mov x0, x19
    bl Lclass
    cbz x0, 8f
    mov x19, x0
    message alloc
    cbz x0, 8f
    mov x19, x0
    select initWithFrame:textContainer:
    mov x0, x19
    mov x2, 0
    fmov d0, xzr
    fmov d1, xzr
    fmov d2, xzr
    fmov d3, xzr
    bl _objc_msgSend
    cbz x0, 8f
    mov x19, x0
    bl Lframe
    cbz w0, 7f
    select setDelegate:
    mov x0, x19
    mov x2, x21
    bl _objc_msgSend
    select addSubview:
    mov x0, x21
    mov x2, x19
    bl _objc_msgSend
    mov x0, x19
    bl _objc_release
    mov x0, x19
    b 9f
7:  mov x0, x19
    bl _objc_release
8:  mov x0, 0
9:  leave_ios
endfunc aui_ios_text_create

function aui_ios_text_frame
    enter_ios
    mov x20, x1
    check_main 8f
    message superview
    mov x21, x0
    bl Lframe
    b 9f
8:  mov w0, 0
9:  leave_ios
endfunc aui_ios_text_frame

function aui_ios_text_focus
    enter_ios
    mov w20, w1
    check_main 8f
    cbz w20, 1f
    message becomeFirstResponder
    b 2f
1:  message resignFirstResponder
2:  and w0, w0, 1
    b 9f
8:  mov w0, 0
9:  leave_ios
endfunc aui_ios_text_focus

function aui_ios_text_destroy
    enter_ios
    check_main 9f
    select setDelegate:
    mov x0, x19
    mov x2, 0
    bl _objc_msgSend
    message resignFirstResponder
    message removeFromSuperview
9:  leave_ios
endfunc aui_ios_text_destroy

/* A low surrogate cannot start a valid boundary. Validate both ends
 * before modifying the native document. */
.macro boundary index
    cmp \index, x24
    b.eq 1f
    select characterAtIndex:
    mov x0, x23
    mov x2, \index
    bl _objc_msgSend
    and w9, w0, 0xfc00
    mov w10, 0xdc00
    cmp w9, w10
    b.eq 8f
1:
.endm
function aui_ios_text_set
    enter_ios
    mov x20, x1
    mov w21, w2
    mov w22, w3
    check_main 8f
    cbz x20, 8f
    add x25, x21, x22
    lsr x9, x25, 31
    cbnz x9, 8f
    message markedTextRange
    cbnz x0, 8f
    get_class NSString
    mov x23, x0
    select stringWithUTF8String:
    mov x0, x23
    mov x2, x20
    bl _objc_msgSend
    cbz x0, 8f
    mov x23, x0
    message length, x23
    mov x24, x0
    cmp x25, x24
    b.hi 8f
    boundary x21
    boundary x25
    select setText:
    mov x0, x19
    mov x2, x23
    bl _objc_msgSend
    select setSelectedRange:
    mov x0, x19
    mov x2, x21
    mov x3, x22
    bl _objc_msgSend
    mov w0, 1
    b 9f
8:  mov w0, 0
9:  leave_ios
endfunc aui_ios_text_set

.macro offset endpoint
    message \endpoint, x24
    mov x26, x0
    select offsetFromPosition:toPosition:
    mov x0, x19
    mov x2, x25
    mov x3, x26
    bl _objc_msgSend
    lsr x9, x0, 31
    cbnz x9, 8f
.endm

function aui_ios_text_read
    enter_ios
    mov x20, x1
    mov w21, w2
    mov x22, x3
    check_main 8f
    cbz x22, 8f
    tbnz w21, 31, 8f
    cbnz x20, 1f
    cbnz w21, 8f
1:  message text
    cbz x0, 8f
    mov x23, x0
    select lengthOfBytesUsingEncoding:
    mov x0, x23
    mov w2, 4                       /* NSUTF8StringEncoding */
    bl _objc_msgSend
    lsr x9, x0, 31
    cbnz x9, 8f
    str w0, [sp, 80]
    cbz x20, 2f
    cmp w0, w21
    b.hs 8f
    select getCString:maxLength:encoding:
    mov x0, x23
    mov x2, x20
    mov x3, x21
    mov w4, 4
    bl _objc_msgSend
    cbz w0, 8f
2:  message selectedRange
    mov x9, 0x7fffffffffffffff
    cmp x0, x9
    b.ne 3f
    mov w0, -1
    mov w1, 0
3:  stp w0, w1, [sp, 84]
    mov w9, -1
    stp w9, wzr, [sp, 92]
    stp xzr, xzr, [sp, 104]
    message markedTextRange
    cbz x0, 4f
    mov x24, x0
    message beginningOfDocument
    mov x25, x0
    offset start
    str w0, [sp, 92]
    offset end
    ldr w9, [sp, 92]
    subs w0, w0, w9
    b.mi 8f
    str w0, [sp, 96]
4:  message selectedTextRange
    cbz x0, 5f
    mov x24, x0
    message end, x24
    mov x24, x0
    message superview
    cbz x0, 5f
    mov x25, x0
    message contentScaleFactor, x25
    str d0, [sp, 120]
    select caretRectForPosition:
    mov x0, x19
    mov x2, x24
    bl _objc_msgSend
    stp d0, d1, [sp, 128]
    stp d2, d3, [sp, 144]
    select convertRect:toView:
    mov x0, x19
    mov x2, x25
    ldp d0, d1, [sp, 128]
    ldp d2, d3, [sp, 144]
    bl _objc_msgSend
    ldr d4, [sp, 120]
    fmul d0, d0, d4
    fmul d1, d1, d4
    fmul d2, d2, d4
    fmul d3, d3, d4
    fcvtns w9, d0
    fcvtns w10, d1
    fcvtns w11, d2
    fcvtns w12, d3
    stp w9, w10, [sp, 104]
    stp w11, w12, [sp, 112]
5:  ldp x9, x10, [sp, 80]
    stp x9, x10, [x22]
    ldr w9, [sp, 96]
    str w9, [x22, 16]
    ldp w9, w10, [sp, 104]
    ldp w11, w12, [sp, 112]
    stp w9, w10, [x22, 20]
    stp w11, w12, [x22, 28]
    ldr w0, [sp, 80]
    b 9f
8:  mov w0, -1
9:  leave_ios
endfunc aui_ios_text_read
