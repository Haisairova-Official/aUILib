/* UIKit canvas. The main thread serializes class registration and all
 * access to the non-object ivar. No global view, retained touch or timer. */
#include "../abi.inc"
#include "ios.inc"

.weak_reference _aui_ios_event
.equ CTX, 0
.equ LIVE, 8
.equ WIDTH, 16
.equ HEIGHT, 20
.equ SCALE, 24
.equ CONTACTS, 48
.equ BYTES, 176
.zerofill __DATA,__bss,Lcanvas_class,8,3
.zerofill __DATA,__bss,Loffset,8,3
.section __TEXT,__cstring,cstring_literals
Lstorage: .asciz "_auiCanvasState"
Lbytes: .asciz "[176C]"
Lrect: .asciz "v@:{CGRect={CGPoint=dd}{CGSize=dd}}"
Lnone: .asciz "v@:"
Lone: .asciz "v@:@"
Ltwo: .asciz "v@:@@"
.text
.macro state dst, view
    adrp \dst, Loffset@PAGE
    ldr \dst, [\dst, Loffset@PAGEOFF]
    add \dst, \view, \dst
.endm

/* Hidden bridge for the separately linked UITextView adapter.
 * x0=canvas, w1=kind, x2=borrowed payload. */
.private_extern _aui_ios_emit
_aui_ios_emit:
    state x9, x0
    ldr w10, [x9, LIVE]
    cbz w10, 1f
    adrp x10, _aui_ios_event@GOTPAGE
    ldr x10, [x10, _aui_ios_event@GOTPAGEOFF]
    cbz x10, 1f
    mov x3, x2
    mov w2, w1
    ldr x1, [x9, CTX]
    br x10
1:  ret

/* Return an existing registered class or atomically publish a new one
 * after every method has been installed. */
Lclass:
    adrp x9, Lcanvas_class@PAGE
    ldr x0, [x9, Lcanvas_class@PAGEOFF]
    cbnz x0, 9f
    enter_ios
    get_class UIView
    cbz x0, Lclass_fail
    literal x1, AuiAsmCanvasV1
    mov x2, 0
    bl _objc_allocateClassPair
    cbz x0, Lclass_fail
    mov x20, x0
    local_addr x1, Lstorage
    mov w2, BYTES
    mov w3, 3
    local_addr x4, Lbytes
    bl _class_addIvar
    cbz w0, Ldispose
    method drawRect:, Ldraw, Lrect, Ldispose
    method layoutSubviews, Llayout, Lnone, Ldispose
    method touchesBegan:withEvent:, Ldown, Ltwo, Ldispose
    method touchesMoved:withEvent:, Lmove, Ltwo, Ldispose
    method touchesEnded:withEvent:, Lup, Ltwo, Ldispose
    method touchesCancelled:withEvent:, Lcancel, Ltwo, Ldispose
    method auiActive:, Lactive, Lone, Ldispose
    method auiInactive:, Linactive, Lone, Ldispose
    method auiBackground:, Lbackground, Lone, Ldispose
    method auiForeground:, Lforeground, Lone, Ldispose
    method auiMemory:, Lmemory, Lone, Ldispose
    mov x0, x20
    bl _objc_registerClassPair
    mov x0, x20
    local_addr x1, Lstorage
    bl _class_getInstanceVariable
    cbz x0, Lclass_fail
    bl _ivar_getOffset
    adrp x9, Loffset@PAGE
    str x0, [x9, Loffset@PAGEOFF]
    adrp x9, Lcanvas_class@PAGE
    str x20, [x9, Lcanvas_class@PAGEOFF]
    mov x0, x20
    b 8f
Ldispose:
    mov x0, x20
    bl _objc_disposeClassPair
Lclass_fail:
    mov x0, 0
8:  leave_ios
9:  ret

.macro observe callback, notification
    select \callback
    mov x25, x1
    select addObserver:selector:name:object:
    mov x0, x24
    mov x2, x21
    mov x3, x25
    adrp x4, \notification@GOTPAGE
    ldr x4, [x4, \notification@GOTPAGEOFF]
    ldr x4, [x4]
    mov x5, 0
    bl _objc_msgSend
.endm
Lcenter:
    enter_ios
    get_class NSNotificationCenter
    mov x20, x0
    message defaultCenter, x20
    leave_ios

function aui_ios_create
    enter_ios
    mov x20, x1
    check_main 8f
    bl Lclass
    cbz x0, 8f
    mov x21, x0
    message alloc, x21
    cbz x0, 8f
    mov x21, x0
    message bounds
    stp d0, d1, [sp, 80]
    stp d2, d3, [sp, 96]
    select initWithFrame:
    mov x0, x21
    ldp d0, d1, [sp, 80]
    ldp d2, d3, [sp, 96]
    bl _objc_msgSend
    cbz x0, 8f
    mov x21, x0
    state x22, x21
    str x20, [x22, CTX]
    select setAutoresizingMask:
    mov x0, x21
    mov w2, 18                    /* flexible width and height */
    bl _objc_msgSend
    select setMultipleTouchEnabled:
    mov x0, x21
    mov w2, 1
    bl _objc_msgSend
    bl Lcenter
    mov x24, x0
    observe auiActive:, _UIApplicationDidBecomeActiveNotification
    observe auiInactive:, _UIApplicationWillResignActiveNotification
    observe auiBackground:, _UIApplicationDidEnterBackgroundNotification
    observe auiForeground:, _UIApplicationWillEnterForegroundNotification
    observe auiMemory:, _UIApplicationDidReceiveMemoryWarningNotification
    mov w9, 1
    str w9, [x22, LIVE]
    select addSubview:
    mov x0, x19
    mov x2, x21
    bl _objc_msgSend
    message setNeedsLayout, x21
    message setNeedsDisplay, x21
    mov x0, x21
    b 9f
8:  mov x0, 0
9:  leave_ios
endfunc aui_ios_create

function aui_ios_redraw
    enter_ios
    check_main 8f
    message setNeedsDisplay
    mov w0, 1
    b 9f
8:  mov w0, 0
9:  leave_ios
endfunc aui_ios_redraw

function aui_ios_destroy
    enter_ios
    check_main 9f
    state x20, x19
    mov x0, x19
    bl Lcancel_all
    str wzr, [x20, LIVE]
    str xzr, [x20, CTX]
    bl Lcenter
    mov x21, x0
    select removeObserver:
    mov x0, x21
    mov x2, x19
    bl _objc_msgSend
    message removeFromSuperview
    mov x0, x19
    bl _objc_release
9:  leave_ios
endfunc aui_ios_destroy

/* UIApplication notifications cancel the whole contact set before pause.
 * UIKit's own touchesCancelled can arrive earlier, so cancellation is idempotent. */
Lactive:
    mov w1, 4
    b Lnotify
Linactive:
    mov w1, 5
    b Lnotify
Lbackground:
    mov w1, 6
    b Lnotify
Lforeground:
    mov w1, 7
    b Lnotify
Lmemory:
    mov w1, 8
Lnotify:
    enter_ios
    mov w20, w1
    cmp w20, 5
    b.eq 1f
    cmp w20, 6
    b.ne 2f
1:  bl Lcancel_all
2:  mov x0, x19
    mov w1, w20
    mov x2, 0
    bl _aui_ios_emit
    cmp w20, 4
    b.ne 3f
    message setNeedsDisplay
3:  leave_ios

/* Conversion from points happens once at the host boundary. */
Llayout:
    enter_ios
    mov x20, x1
    get_class UIView
    stp x19, x0, [sp, 80]
    add x0, sp, 80
    mov x1, x20
    bl _objc_msgSendSuper
    state x20, x19
    ldr w9, [x20, LIVE]
    cbz w9, 9f
    message contentScaleFactor
    str d0, [sp, 120]
    mov w9, 1000
    ucvtf d1, w9
    fmul d1, d1, d0
    fcvtns w21, d1
    message bounds
    ldr d4, [sp, 120]
    fmul d2, d2, d4
    fmul d3, d3, d4
    fcvtns w22, d2
    fcvtns w23, d3
    ldp w9, w10, [x20, WIDTH]
    cmp w9, w22
    ccmp w10, w23, 0, eq
    ldr w9, [x20, SCALE]
    ccmp w9, w21, 0, eq
    b.eq 1f
    mov x0, x19
    bl Lcancel_all
    message setNeedsDisplay
1:  stp w22, w23, [x20, WIDTH]
    str w21, [x20, SCALE]
    message safeAreaInsets
    ldr d4, [sp, 120]
    fmul d0, d0, d4
    fmul d1, d1, d4
    fmul d2, d2, d4
    fmul d3, d3, d4
    fcvtns w9, d0
    fcvtns w10, d1
    fcvtns w11, d2
    fcvtns w12, d3
    stp w9, w10, [x20, 28]
    stp w11, w12, [x20, 36]
    mov x0, x19
    mov w1, 1
    add x2, x20, WIDTH
    bl _aui_ios_emit
9:  leave_ios

/* Render into an independent little-endian premultiplied BGRA buffer.
 * The UIKit context may be opaque or GPU-backed. Never expose it as pixels. */
Ldraw:
    enter_ios
    state x20, x19
    ldr w9, [x20, LIVE]
    cbz w9, 9f
    ldp w21, w22, [x20, WIDTH]
    sub w9, w21, 1
    cmp w9, 16384
    b.hs 9f
    sub w9, w22, 1
    cmp w9, 16384
    b.hs 9f
    bl _UIGraphicsGetCurrentContext
    cbz x0, 9f
    mov x23, x0
    bl _CGColorSpaceCreateDeviceRGB
    cbz x0, 9f
    mov x24, x0
    mov x5, x0
    mov x0, 0
    mov x1, x21
    mov x2, x22
    mov x3, 8
    lsl x4, x21, 2
    mov w6, 0x2002
    bl _CGBitmapContextCreate
    mov x25, x0
    mov x0, x24
    bl _CGColorSpaceRelease
    cbz x25, 9f
    mov x0, x25
    bl _CGBitmapContextGetData
    cbz x0, 8f
    str x0, [sp, 80]
    stp w21, w22, [sp, 88]
    mov x0, x25
    bl _CGBitmapContextGetBytesPerRow
    tst x0, 3
    b.ne 8f
    lsr x0, x0, 2
    cmp x0, x21
    b.lo 8f
    lsr x9, x0, 31
    cbnz x9, 8f
    str w0, [sp, 96]
    mov x0, x19
    mov w1, 2
    add x2, sp, 80
    bl _aui_ios_emit
    mov x0, x25
    bl _CGBitmapContextCreateImage
    cbz x0, 8f
    mov x26, x0
    message bounds
    stp d2, d3, [sp, 112]
    mov x0, x23
    bl _CGContextSaveGState
    mov x0, x23
    fmov d0, xzr
    ldr d1, [sp, 120]
    bl _CGContextTranslateCTM
    mov x0, x23
    fmov d0, 1.0
    fmov d1, -1.0
    bl _CGContextScaleCTM
    mov x0, x23
    mov x1, x26
    fmov d0, xzr
    fmov d1, xzr
    ldp d2, d3, [sp, 112]
    bl _CGContextDrawImage
    mov x0, x23
    bl _CGContextRestoreGState
    mov x0, x26
    bl _CGImageRelease
8:  mov x0, x25
    bl _CGContextRelease
9:  leave_ios

/* UITouch identities remain stable for a gesture. Map them to compact,
 * nonzero ids without truncating pointers or retaining UIKit objects. */
Ldown:
    mov w1, 1
    b Ltouch
Lmove:
    mov w1, 2
    b Ltouch
Lup:
    mov w1, 3
    b Ltouch
Lcancel:
    mov w1, 4
Ltouch:
    enter_ios
    mov w20, w1
    mov x21, x2
    state x22, x19
    ldr w9, [x22, LIVE]
    cbz w9, 9f
    add x22, x22, CONTACTS
    message contentScaleFactor
    str d0, [sp, 112]
    fmov d1, 8.0
    fmul d1, d0, d1
    fcvtns w9, d1
    str w9, [sp, 100]
    str w20, [sp, 80]
    message objectEnumerator, x21
    mov x21, x0
1:  message nextObject, x21
    cbz x0, 9f
    mov x23, x0
    mov w24, 0
    mov w25, -1
2:  ldr x9, [x22, x24, lsl 3]
    cmp x9, x23
    b.eq 4f
    cbnz x9, 3f
    mov w25, w24
3:  add w24, w24, 1
    cmp w24, 16
    b.lo 2b
    cmp w20, 1
    b.ne 1b
    tbnz w25, 31, 1b
    mov w24, w25
    str x23, [x22, x24, lsl 3]
4:  cmp w20, 3
    b.lo 5f
    str xzr, [x22, x24, lsl 3]
5:  add w9, w24, 1
    str w9, [sp, 84]
    select locationInView:
    mov x0, x23
    mov x2, x19
    bl _objc_msgSend
    ldr d2, [sp, 112]
    fmul d0, d0, d2
    fmul d1, d1, d2
    fcvtns w9, d0
    fcvtns w10, d1
    stp w9, w10, [sp, 88]
    message timestamp, x23
    mov w9, 1000
    ucvtf d1, w9
    fmul d0, d0, d1
    fcvtzu x9, d0
    str w9, [sp, 96]
    mov x0, x19
    mov w1, 3
    add x2, sp, 80
    bl _aui_ios_emit
    b 1b
9:  leave_ios

Lcancel_all:
    state x9, x0
    add x9, x9, CONTACTS
    mov x10, 16
    mov x11, 0
1:  ldr x12, [x9]
    str xzr, [x9], 8
    orr x11, x11, x12
    subs x10, x10, 1
    b.ne 1b
    cbz x11, 2f
    sub sp, sp, 48
    stp x29, x30, [sp, 32]
    add x29, sp, 32
    mov w1, 3
    mov x2, sp
    mov x9, 5
    /* CANCEL_ALL has no coordinates. Keep its stamp and slop zero. */
    stp x9, xzr, [sp]
    str xzr, [sp, 16]
    bl _aui_ios_emit
    ldp x29, x30, [sp, 32]
    add sp, sp, 48
2:  ret
