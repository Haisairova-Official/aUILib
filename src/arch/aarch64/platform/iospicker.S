/* One private NSObject delegate per open-in-place request. Its indexed
 * storage retains the controller and, on success, one security-scoped URL.
 * A terminal transition detaches UIKit before invoking application code. */
#include "../abi.inc"
#include "ios.inc"
.equ CONTROLLER, 0
.equ URL, 8
.equ HANDLER, 16
.equ CONTEXT, 24
.equ ID, 32
.equ PHASE, 36
.equ BYTES, 40
.zerofill __DATA,__bss,Lpicker_class,8,3
.section __TEXT,__cstring,cstring_literals
Lone: .asciz "v@:@"
Ltwo: .asciz "v@:@@"
.text

Lclass:
    adrp x9, Lpicker_class@PAGE
    ldr x0, [x9, Lpicker_class@PAGEOFF]
    cbnz x0, 9f
    enter_ios
    get_class NSObject
    cbz x0, 8f
    literal x1, AuiAsmDocumentDelegateV1
    mov x2, 0
    bl _objc_allocateClassPair
    cbz x0, 8f
    mov x20, x0
    method documentPicker:didPickDocumentsAtURLs:, Lpicked, Ltwo, Lbad_class
    method documentPickerWasCancelled:, Lcancelled, Lone, Lbad_class
    method presentationControllerDidDismiss:, Lsheet, Lone, Lbad_class
    mov x0, x20
    bl _objc_registerClassPair
    adrp x9, Lpicker_class@PAGE
    str x20, [x9, Lpicker_class@PAGEOFF]
    mov x0, x20
    b 8f
Lbad_class:
    mov x0, x20
    bl _objc_disposeClassPair
    mov x0, 0
8:  leave_ios
9:  ret

function aui_ios_picker_open
    enter_ios
    mov w20, w1
    mov w21, w2
    mov x22, x3
    mov x23, x4
    check_main 8f
    sub w9, w20, 1
    cmp w9, 1
    b.hi 8f
    cmp w21, 0
    b.le 8f
    cbz x22, 8f
    message presentedViewController
    cbnz x0, 8f
    message viewIfLoaded
    cbz x0, 8f
    mov x24, x0
    message window, x24
    cbz x0, 8f
    bl Lclass
    cbz x0, 8f
    mov w1, BYTES
    bl _class_createInstance
    cbz x0, 8f
    mov x24, x0
    message init, x24
    cbz x0, 8f
    mov x24, x0
    bl _object_getIndexedIvars
    mov x25, x0
    stp x22, x23, [x25, HANDLER]
    str w21, [x25, ID]
    get_class NSArray
    mov x26, x0
    select arrayWithObject:
    mov x0, x26
    cmp w20, 2
    b.eq 1f
    adrp x2, _UTTypeData@GOTPAGE
    ldr x2, [x2, _UTTypeData@GOTPAGEOFF]
    b 2f
1:  adrp x2, _UTTypeFolder@GOTPAGE
    ldr x2, [x2, _UTTypeFolder@GOTPAGEOFF]
2:  ldr x2, [x2]
    bl _objc_msgSend
    cbz x0, 7f
    mov x26, x0
    get_class UIDocumentPickerViewController
    cbz x0, 7f
    mov x20, x0
    message alloc, x20
    cbz x0, 7f
    mov x20, x0
    select initForOpeningContentTypes:asCopy:
    mov x0, x20
    mov x2, x26
    mov w3, 0
    bl _objc_msgSend
    cbz x0, 7f
    mov x20, x0
    str x0, [x25, CONTROLLER]
    select setDelegate:
    mov x0, x20
    mov x2, x24
    bl _objc_msgSend
    select presentViewController:animated:completion:
    mov x0, x19
    mov x2, x20
    mov w3, 1
    mov x4, 0
    bl _objc_msgSend
    message presentationController, x20
    cbz x0, 3f
    mov x26, x0
    select setDelegate:
    mov x0, x26
    mov x2, x24
    bl _objc_msgSend
3:  mov x0, x24
    b 9f
7:  mov x0, x24
    bl _objc_release
8:  mov x0, 0
9:  leave_ios
endfunc aui_ios_picker_open

function aui_ios_picker_url
    enter_ios
    check_main 8f
    mov x0, x19
    bl _object_getIndexedIvars
    ldr x0, [x0, URL]
    b 9f
8:  mov x0, 0
9:  leave_ios
endfunc aui_ios_picker_url

/* Reasons: delegate cancellation, pick, explicit cancellation, silent close.
 * The presentation delegate handles swipe-to-dismiss on sheet presentations. */
Lsheet:
    mov x2, 0
Lcancelled:
    mov x3, 0
    mov w4, 0
    b Lfinish
Lpicked:
    mov w4, 1
    b Lfinish
Lsilent:
    mov w4, 3
    b Lexplicit
function aui_ios_picker_cancel
    mov w4, 2
Lexplicit:
    mov x2, 0
    mov x3, 0
Lfinish:
    enter_ios
    mov x21, x2
    mov x22, x3
    mov w23, w4
    check_main 8f
    mov x0, x19
    bl _object_getIndexedIvars
    mov x20, x0
    ldr w9, [x20, PHASE]
    cbnz w9, 8f
    ldr x24, [x20, CONTROLLER]
    cbz x21, 1f
    cmp x21, x24
    b.ne 8f
1:  mov w9, 1
    str w9, [x20, PHASE]
    mov x0, x19
    bl _objc_retain
    select setDelegate:
    mov x0, x24
    mov x2, 0
    bl _objc_msgSend
    message presentationController, x24
    cbz x0, 2f
    mov x25, x0
    select setDelegate:
    mov x0, x25
    mov x2, 0
    bl _objc_msgSend
2:  mov w25, 0
    cmp w23, 1
    b.eq Lgrant
    b.lo Lnotify
    select dismissViewControllerAnimated:completion:
    mov x0, x24
    mov w2, 0
    mov x3, 0
    bl _objc_msgSend
    cmp w23, 3
    b.eq Lfinished
    b Lnotify
Lgrant:
    mov w25, -2
    cbz x22, Lnotify
    message firstObject, x22
    cbz x0, Lnotify
    mov x26, x0
    mov w25, -1
    message startAccessingSecurityScopedResource, x26
    tbz w0, 0, Lnotify
    mov x0, x26
    bl _objc_retain
    str x0, [x20, URL]
    mov w25, 1
Lnotify:
    mov w9, 100
    stp w9, wzr, [sp, 80]
    stp wzr, w25, [sp, 88]
    str xzr, [sp, 96]
    ldr x9, [x20, HANDLER]
    ldr x0, [x20, CONTEXT]
    ldr w1, [x20, ID]
    add x2, sp, 80
    blr x9
Lfinished:
    mov x0, x19
    bl _objc_release
    mov w0, 1
    b 9f
8:  mov w0, 0
9:  leave_ios
endfunc aui_ios_picker_cancel

function aui_ios_picker_close
    enter_ios
    check_main 9f
    mov x0, x19
    bl Lsilent
    mov x0, x19
    bl _object_getIndexedIvars
    mov x20, x0
    ldr w9, [x20, PHASE]
    cmp w9, 2
    b.eq 9f
    mov w9, 2
    str w9, [x20, PHASE]
    ldr x21, [x20, URL]
    cbz x21, 1f
    str xzr, [x20, URL]
    message stopAccessingSecurityScopedResource, x21
    mov x0, x21
    bl _objc_release
1:  ldr x0, [x20, CONTROLLER]
    str xzr, [x20, CONTROLLER]
    bl _objc_release
    mov x0, x19
    bl _objc_release
9:  leave_ios
endfunc aui_ios_picker_close
