/* System EditText in a titleless, non-modal Dialog. NativeActivity owns the
 * canvas surface and input queue. The dialog supplies a DecorView and
 * EditableInputConnection without a Java subclass or a second app process.
 * JNIEnv indices are from the public JNI function table. Never use x18. */
#include "../abi.inc"
.macro adapter name,op
    function aui_android_ime_\name
    mov w5, \op
    b .Lentry
    endfunc aui_android_ime_\name
.endm
adapter open,0
adapter layout,1
adapter focus,2
adapter read,3
adapter close,4

.macro address reg,name
    adrp \reg, .L\name
    add \reg, \reg, :lo12:.L\name
.endm
.macro raw index
    mov x0, x19
    ldr x16, [x20, 8*\index]
    blr x16
.endm
.macro jni index
    ldr x16, [x20, 8*\index]
    bl .Lchecked
.endm
.macro klass name
    address x1, \name
    jni 6                       /* FindClass */
    cbz x0, .Lfailed
    mov x27, x0
.endm
/* A-method calls use a jvalue[] in the first 40 bytes of our frame. */
.macro invoke receiver,method,sig,slot=63
    mov x1, \receiver
    address x2, \method
    address x3, \sig
    mov w4, \slot
    bl .Lmethod
.if (\slot == 30) || (\slot == 36)
    cbz x0, .Lfailed
.endif
.endm
.macro put name,value,slot=109
    address x2, \name
    mov x3, \value
    mov w4, \slot
    bl .Lfield
.endm
/* Physical canvas coordinates -> dialog origin relative to the visible
 * screen frame. This accounts for edge-to-edge activities and for a
 * status bar already included in the NativeActivity content inset. */
.macro map_axis origin,limit,offset
    address x2, \origin
    mov w4, 100                   /* GetIntField */
    bl .Lfield
    str w0, [sp, 72]
    address x2, \limit
    mov w4, 100
    bl .Lfield
    ldr w1, [sp, 72]
    ldr w2, [x23, 8+\offset]
    sub w0, w0, w1
    sub w0, w0, w2
    ldr w2, [x23, \offset]
    ldr w3, [sp, 64+\offset]
    add w2, w2, w3
    sub w2, w2, w1
    cmp w2, w0
    csel w2, w2, w0, lt
    cmp w2, 0
    csel w2, w2, wzr, gt
    str w2, [sp, 64+\offset]
.endm
/* The separate NativeActivity probe can report a failing stage and Java
 * exception. Neither diagnostics nor their log dependencies ship in aUI. */
.macro probe stage
#ifdef AUI_ANDROID_IME_PROBE
    mov w16, \stage
    str w16, [sp, 104]
#endif
.endm

.section .text.androidime,"ax",%progbits
.Lentry:
    sub sp, sp, 208
    stp x19, x20, [sp, 112]
    stp x21, x22, [sp, 128]
    stp x23, x24, [sp, 144]
    stp x25, x26, [sp, 160]
    stp x27, x28, [sp, 176]
    stp x29, x30, [sp, 192]
    mov x29, 0
    cmp w5, 3
    b.ne 1f
    mov w29, -1
    tbnz w3, 31, .Lreturn
    cbz w3, 1f
    cbz x2, .Lreturn
    strb wzr, [x2]
1:  cbz x0, .Lreturn
    cbz x1, .Lreturn
    ldp x19, x21, [x0, 16]      /* env, clazz */
    cbz x19, .Lreturn
    cbz x21, .Lreturn
    ldr x20, [x19]
    mov x22, x1
    mov x23, x2
    mov x24, x3
    mov x25, x4
    str w5, [sp, 88]
    cmp w5, 4
    csel x6, x22, xzr, eq
    str x6, [sp, 40]             /* global to release on exit */
    mov w1, 32
    raw 19                        /* PushLocalFrame */
    cbnz w0, .LnoFrame
    probe 0
    ldr w5, [sp, 88]
    cmp w5, 3
    b.eq .Lread
    cmp w5, 2
    b.eq .Lfocus
    cmp w5, 4
    b.eq .Lmanager
    cbnz w5, 2f
    mov x24, x23                 /* open: initial UTF-8 */
    mov x23, x22
2:  cbz x23, .Lfailed
    ldp w6, w7, [x23, 8]
    sub w6, w6, 1
    sub w7, w7, 1
    cmp w6, 16384
    b.hs .Lfailed
    cmp w7, 16384
    b.hs .Lfailed
    cbnz w5, .Lmanager

    probe 1
    klass EditText
    str x21, [sp]
    invoke x27,init,contextCtor,30
    mov x22, x0
    mov w1, 1                    /* TYPE_CLASS_TEXT, single line */
    str x1, [sp]
    invoke x22,setInputType,intVoid
    mov w1, 6
    movk w1, 0x1000, lsl 16      /* ACTION_DONE | FLAG_NO_EXTRACT_UI */
    str x1, [sp]
    invoke x22,setImeOptions,intVoid
    mov w1, 0xfafc
    movk w1, 0xfff8, lsl 16
    str x1, [sp]
    invoke x22,setBackgroundColor,intVoid
    mov w1, 0x172a
    movk w1, 0xff0f, lsl 16
    str x1, [sp]
    invoke x22,setTextColor,intVoid
    probe 2
    cbz x24, .Lrequest
    mov w25, 0
1:  ldrb w1, [x24, x25]
    cbz w1, 2f
    adds w25, w25, 1
    b.vs .Lfailed
    b 1b
2:  cbz w25, .Lrequest
    /* JNI strings use Modified UTF-8. Decode standard user UTF-8 via
     * String(byte[], "UTF-8") so supplementary characters stay intact. */
    mov w1, w25
    jni 176                       /* NewByteArray */
    cbz x0, .Lfailed
    str x0, [sp]
    mov x1, x0
    mov w2, 0
    mov w3, w25
    mov x4, x24
    jni 208                       /* SetByteArrayRegion */
    address x1, utf8
    jni 167                       /* NewStringUTF: ASCII charset name only */
    cbz x0, .Lfailed
    str x0, [sp, 8]
    klass String
    invoke x27,init,bytesCtor,30
    str x0, [sp]
    mov x1, x0
    jni 164                       /* GetStringLength in UTF-16 units */
    mov w24, w0
    klass EditText
    invoke x22,setText,sequenceVoid
    str x24, [sp]
    invoke x22,setSelection,intVoid
.Lrequest:
    probe 3
    invoke x22,requestFocus,boolResult,39
    tst w0, 255
    b.eq .Lfailed

.Lmanager:
    probe 4
    ldr w1, [sp, 88]
    cmp w1, 4
    b.eq .Lmove
    klass Activity
    invoke x21,getWindow,windowResult,36
    mov x24, x0
    klass Window
    invoke x24,getDecorView,viewResult,36
    mov x24, x0
    mov w1, 2
    jni 179                       /* NewIntArray */
    cbz x0, .Lfailed
    str x0, [sp]
    klass View
    invoke x24,getLocationOnScreen,intsVoid
    ldr x1, [sp]
    mov w2, 0
    mov w3, 2
    add x4, sp, 64
    jni 203                       /* GetIntArrayRegion */
    klass Rect
    invoke x27,init,voidResult,30
    mov x25, x0
    str x0, [sp]
    klass View
    invoke x24,getWindowVisibleDisplayFrame,rectVoid
    klass Rect
    map_axis left,right,0
    map_axis top,bottom,4
    ldr w1, [sp, 88]
    cbnz w1, .Lmove
    /* AOSP Editor disables selection controllers on all subwindows,
     * including TYPE_APPLICATION_PANEL and PopupWindow. A normal dialog
     * also provides the DecorView that hosts floating text actions. */
    klass Dialog
    mov w1, 0x023c
    movk w1, 0x0103, lsl 16       /* Theme_Material_Light_Dialog_NoActionBar */
    stp x21, x1, [sp]
    invoke x27,init,dialogCtor,30
    mov x24, x0
    str xzr, [sp]
    invoke x24,setCanceledOnTouchOutside,boolVoid
    str x22, [sp]
    invoke x24,setContentView,viewVoid
    probe 5
    str x24, [sp]
    klass View
    invoke x22,setTag,objectVoid
    b .Lwindow
.Lmove:
    klass View
    invoke x22,getTag,objectResult,36
    mov x24, x0
    ldr w1, [sp, 88]
    cmp w1, 4
    b.eq .Lclose
.Lwindow:
    klass Dialog
    invoke x24,getWindow,windowResult,36
    str x0, [sp, 96]
    mov x25, x0
    probe 6
    klass Window
    ldr w1, [sp, 88]
    cbnz w1, .Lattrs
    mov w1, 0x000d
    movk w1, 0x0106, lsl 16       /* android.R.color.transparent */
    str x1, [sp]
    invoke x25,setBackgroundDrawableResource,intVoid
    mov w1, 0x20                  /* NOT_TOUCH_MODAL, clear DIM_BEHIND,
                                  * NOT_FOCUSABLE and ALT_FOCUSABLE_IM */
    mov w2, 0x2a
    movk w2, 2, lsl 16
    stp x1, x2, [sp]
    invoke x25,setFlags,twoIntsVoid
.Lattrs:
    invoke x25,getAttributes,attrsResult,36
    mov x25, x0
    probe 7
    klass Params
    put windowAnimations,xzr
    mov w0, 0x33                  /* TOP | LEFT */
    put gravity,x0
    mov w0, 0x15                  /* ADJUST_RESIZE | STATE_ALWAYS_VISIBLE */
    put softInputMode,x0
    ldr w0, [x23, 8]
    put width,x0
    ldr w0, [x23, 12]
    put height,x0
    ldr w0, [sp, 64]
    put x,x0
    ldr w0, [sp, 68]
    put y,x0
    klass Window
    str x25, [sp]
    ldr x1, [sp, 96]
    invoke x1,setAttributes,attrsVoid
    ldr w1, [sp, 88]
    cbnz w1, .Lok
    probe 8
    mov x1, x22
    jni 21                        /* NewGlobalRef before attaching */
    cbz x0, .Lfailed
    str x0, [sp, 40]
    probe 9
    klass Dialog
    invoke x24,show,voidResult
    ldr x29, [sp, 40]
    str xzr, [sp, 40]             /* ownership to caller */
    b .Lpop
.Lclose:
    klass Dialog
    invoke x24,dismiss,voidResult
    b .Lok

.Lfocus:
    probe 10
    address x1, inputMethod
    jni 167
    cbz x0, .Lfailed
    str x0, [sp]
    klass Activity
    invoke x21,getSystemService,serviceResult,36
    mov x24, x0
    klass View
    cbz w23, .Lhide
    probe 11
    invoke x22,getTag,objectResult,36
    mov x25, x0
    klass Dialog
    invoke x25,show,voidResult
    klass View
    invoke x22,requestFocus,boolResult,39
    tst w0, 255
    b.eq .Lfailed
    stp x22, xzr, [sp]
    klass Imm
    invoke x24,showSoftInput,showResult,39
    b .Lok
.Lhide:
    probe 12
    invoke x22,getWindowToken,binderResult,36
    stp x0, xzr, [sp]
    probe 13
    klass Imm
    invoke x24,hideSoftInputFromWindow,hideResult,39
    probe 14
    klass View
    invoke x22,clearFocus,voidResult
    b .Lok

/* No cached local references. The editable, selection and composition are
 * sampled synchronously on the owning UI thread, before returning to Java. */
.Lread:
    klass EditText
    invoke x22,getText,editableResult,36
    str x0, [sp]
    cbz x25, 1f
    invoke x22,getSelectionStart,intResult,51
    str w0, [sp, 64]
    invoke x22,getSelectionEnd,intResult,51
    str w0, [sp, 68]
    klass BaseConnection
    invoke x27,getComposingSpanStart,spanInt,131
    str w0, [sp, 72]
    invoke x27,getComposingSpanEnd,spanInt,131
    str w0, [sp, 76]
1:  klass Object
    ldr x1, [sp]
    invoke x1,toString,stringResult,36
    mov x22, x0
    mov x1, x22
    jni 164
    str w0, [sp, 96]
    mov x1, x22
    mov x2, xzr
    jni 165                       /* GetStringChars */
    cbz x0, .Lfailed
    mov x27, x0
    ldr w1, [sp, 96]
    mov x2, x23
    mov w3, w24
    mov x4, x25
    add x5, sp, 64
    bl .Lencode
    mov w29, w0
    mov x1, x22
    mov x2, x27
    raw 166                       /* ReleaseStringChars */
    b .Lpop

/* JNI helpers share the adapter's frame. x19=JNIEnv*, x20=JNI table,
 * x27=current class. All JNI entries use AAPCS64 and the jvalue[] forms. */
.Lmethod:
    str x30, [sp, 80]
    stp x1, x4, [sp, 48]
    mov x1, x27
    cmp w4, 131
    b.eq 1f
    jni 33                        /* GetMethodID */
    b 2f
1:  jni 113                       /* GetStaticMethodID */
2:  cbz x0, .Lfailed
    mov x2, x0
    ldp x1, x16, [sp, 48]
    mov x3, sp
    ldr x16, [x20, x16, lsl 3]
    bl .Lchecked
    ldr x30, [sp, 80]
    ret
.Lfield:
    str x30, [sp, 80]
    stp x3, x4, [sp, 48]
    mov x1, x27
    address x3, intField
    jni 94                        /* GetFieldID */
    cbz x0, .Lfailed
    mov x2, x0
    mov x1, x25
    ldp x3, x16, [sp, 48]
    ldr x16, [x20, x16, lsl 3]
    bl .Lchecked
    ldr x30, [sp, 80]
    ret
.Lchecked:
    mov x28, x30
    mov x0, x19
    blr x16
    mov x26, x0
    raw 228                       /* ExceptionCheck */
    tst w0, 255                  /* jboolean: high bits are unspecified */
    b.ne .Lfailed
    mov x0, x26
    ret x28
.LnoFrame:
    raw 17
    b .Lrelease
.Lfailed:
#ifdef AUI_ANDROID_IME_PROBE
    raw 228
    tst w0, 255
    b.eq 1f
    raw 16                        /* ExceptionDescribe (test only) */
1:  ldr w0, [sp, 88]
    ldr w1, [sp, 104]
    bl aui_android_ime_test_failure
#endif
    raw 17                        /* ExceptionClear */
    b .Lpop
.Lok:
    mov w29, 1
.Lpop:
    mov x1, xzr
    raw 20                        /* PopLocalFrame */
.Lrelease:
    ldr x1, [sp, 40]
    cbz x1, .Lreturn
    raw 22                        /* DeleteGlobalRef */
.Lreturn:
    mov x0, x29
    ldp x19, x20, [sp, 112]
    ldp x21, x22, [sp, 128]
    ldp x23, x24, [sp, 144]
    ldp x25, x26, [sp, 160]
    ldp x27, x28, [sp, 176]
    ldp x29, x30, [sp, 192]
    add sp, sp, 208
    ret

/* Encode one Java string and map four independent UTF-16 indices in one
 * pass. A cursor bisecting a surrogate pair snaps to the start of the
 * scalar. An isolated surrogate or embedded NUL is represented by U+FFFD. */
.Lencode:
    mov w6, 0                    /* UTF-16 index */
    mov w7, 0                    /* UTF-8 bytes */
    cbz x4, .Lscan
    ldr q0, [x5]
    movi v1.16b, 0xff
.Lscan:
    cbz x4, 1f
    dup v2.4s, w6
    dup v3.4s, w7
    cmeq v2.4s, v0.4s, v2.4s
    bit v1.16b, v3.16b, v2.16b
1:  cmp w6, w1
    b.hs .Lencoded
    ldrh w8, [x0, x6, lsl 1]
    add w6, w6, 1
    cbz w8, .Lreplacement
    cmp w8, 128
    b.lo .Lascii
    cmp w8, 2048
    b.lo .Ltwo
    sub w9, w8, 0xd000
    sub w9, w9, 0x800
    cmp w9, 2048
    b.hs .Lthree
    cmp w9, 1024
    b.hs .Lreplacement
    cmp w6, w1
    b.hs .Lreplacement
    ldrh w10, [x0, x6, lsl 1]
    sub w10, w10, 0xd000
    sub w10, w10, 0xc00
    cmp w10, 1024
    b.hs .Lreplacement
    add w8, w10, w9, lsl 10
    add w8, w8, 0x10000
    cbz x4, 2f
    dup v2.4s, w6
    cmeq v2.4s, v0.4s, v2.4s
    bit v1.16b, v3.16b, v2.16b
2:  add w6, w6, 1
    mov w10, 4
    mov w9, 0xf0
    b .Lbytes
.Lreplacement:
    mov w8, 0xfffd
.Lthree:
    mov w10, 3
    mov w9, 0xe0
    b .Lbytes
.Ltwo:
    mov w10, 2
    mov w9, 0xc0
.Lbytes:
    add x11, x2, x7
    adds w7, w7, w10
    b.vs .Loverflow
    cmp w7, w3
    b.hs .Lscan
    sub w10, w10, 1
1:  and w12, w8, 63
    orr w12, w12, 128
    strb w12, [x11, x10]
    lsr w8, w8, 6
    subs w10, w10, 1
    b.ne 1b
    orr w8, w8, w9
    strb w8, [x11]
    b .Lscan
.Lascii:
    adds w7, w7, 1
    b.vs .Loverflow
    cmp w7, w3
    b.hs .Lscan
    add x11, x2, x7
    strb w8, [x11, -1]
    b .Lscan
.Loverflow:
    mov w7, -1
    b .Lterminate
.Lencoded:
    cbz x4, .Lterminate
    str q1, [x4]
.Lterminate:
    cbz w3, 1f
    cmp w7, w3
    csel w8, w7, wzr, lo
    strb wzr, [x2, x8]
1:  mov w0, w7
    ret

.section .rodata.str1.1,"aMS",%progbits,1
.LActivity:           .asciz "android/app/Activity"
.LDialog:             .asciz "android/app/Dialog"
.LdialogCtor:          .asciz "(Landroid/content/Context;I)V"
.LsetCanceledOnTouchOutside: .asciz "setCanceledOnTouchOutside"
.LsetContentView:      .asciz "setContentView"
.LsetTag:              .asciz "setTag"
.LgetTag:              .asciz "getTag"
.LsetBackgroundDrawableResource: .asciz "setBackgroundDrawableResource"
.LsetFlags:            .asciz "setFlags"
.LgetAttributes:       .asciz "getAttributes"
.LsetAttributes:       .asciz "setAttributes"
.LwindowAnimations:    .asciz "windowAnimations"
.Lshow:                .asciz "show"
.Ldismiss:             .asciz "dismiss"
.LboolVoid:            .asciz "(Z)V"
.LtwoIntsVoid:         .asciz "(II)V"
.LobjectVoid:          .asciz "(Ljava/lang/Object;)V"
.LobjectResult:        .asciz "()Ljava/lang/Object;"
.LattrsResult:         .asciz "()Landroid/view/WindowManager$LayoutParams;"
.LattrsVoid:           .asciz "(Landroid/view/WindowManager$LayoutParams;)V"
.LEditText:           .asciz "android/widget/EditText"
.LView:               .asciz "android/view/View"
.LWindow:             .asciz "android/view/Window"
.LRect:               .asciz "android/graphics/Rect"
.LgetLocationOnScreen: .asciz "getLocationOnScreen"
.LgetWindowVisibleDisplayFrame: .asciz "getWindowVisibleDisplayFrame"
.LintsVoid:           .asciz "([I)V"
.LrectVoid:           .asciz "(Landroid/graphics/Rect;)V"
.Lleft:               .asciz "left"
.Ltop:                .asciz "top"
.Lright:              .asciz "right"
.Lbottom:             .asciz "bottom"
.LParams:             .asciz "android/view/WindowManager$LayoutParams"
.LImm:                .asciz "android/view/inputmethod/InputMethodManager"
.LBaseConnection:     .asciz "android/view/inputmethod/BaseInputConnection"
.LObject:             .asciz "java/lang/Object"
.LString:             .asciz "java/lang/String"
.Lutf8:               .asciz "UTF-8"
.LinputMethod:        .asciz "input_method"
.Linit:               .asciz "<init>"
.LsetInputType:       .asciz "setInputType"
.LsetImeOptions:      .asciz "setImeOptions"
.LsetText:            .asciz "setText"
.LsetSelection:       .asciz "setSelection"
.LsetTextColor:       .asciz "setTextColor"
.LsetBackgroundColor: .asciz "setBackgroundColor"
.LrequestFocus:       .asciz "requestFocus"
.LclearFocus:         .asciz "clearFocus"
.LgetWindow:          .asciz "getWindow"
.LgetDecorView:       .asciz "getDecorView"
.LgetWindowToken:     .asciz "getWindowToken"
.LgetSystemService:   .asciz "getSystemService"
.LshowSoftInput:      .asciz "showSoftInput"
.LhideSoftInputFromWindow: .asciz "hideSoftInputFromWindow"
.LgetText:            .asciz "getText"
.LgetSelectionStart:  .asciz "getSelectionStart"
.LgetSelectionEnd:    .asciz "getSelectionEnd"
.LgetComposingSpanStart: .asciz "getComposingSpanStart"
.LgetComposingSpanEnd: .asciz "getComposingSpanEnd"
.LtoString:           .asciz "toString"
.LcontextCtor:        .asciz "(Landroid/content/Context;)V"
.LbytesCtor:          .asciz "([BLjava/lang/String;)V"
.LsequenceVoid:       .asciz "(Ljava/lang/CharSequence;)V"
.LintVoid:            .asciz "(I)V"
.LvoidResult:         .asciz "()V"
.LboolResult:         .asciz "()Z"
.LintResult:          .asciz "()I"
.LwindowResult:       .asciz "()Landroid/view/Window;"
.LviewResult:         .asciz "()Landroid/view/View;"
.LbinderResult:       .asciz "()Landroid/os/IBinder;"
.LviewVoid:           .asciz "(Landroid/view/View;)V"
.LserviceResult:      .asciz "(Ljava/lang/String;)Ljava/lang/Object;"
.LshowResult:         .asciz "(Landroid/view/View;I)Z"
.LhideResult:         .asciz "(Landroid/os/IBinder;I)Z"
.LeditableResult:     .asciz "()Landroid/text/Editable;"
.LspanInt:            .asciz "(Landroid/text/Spannable;)I"
.LstringResult:       .asciz "()Ljava/lang/String;"
.LintField:           .asciz "I"
.Lgravity:            .asciz "gravity"
.LsoftInputMode:      .asciz "softInputMode"
.Lwidth:              .asciz "width"
.Lheight:             .asciz "height"
.Lx:                  .asciz "x"
.Ly:                  .asciz "y"
