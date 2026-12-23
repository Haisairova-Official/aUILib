/* System text rendering into a clipped region of the CPU canvas. Java
 * int colors are AARRGGBB, matching aUI before NativeActivity presentation.
 * All resources live in this main-thread call's local JNI frame. */
#include "../abi.inc"
.macro addr reg,label
    adrp \reg, .L\label
    add \reg, \reg, :lo12:.L\label
.endm
.macro raw n
    mov x0, x19
    ldr x16, [x20, 8*\n]
    blr x16
.endm
.macro jni n
    ldr x16, [x20, 8*\n]
    bl .Lchecked
.endm
.macro klass label
    addr x1, \label
    jni 6
    cbz x0, .Lfailed
    mov x27, x0
.endm
.macro method obj,name,sig,slot=63
    mov x1, \obj
    addr x2, \name
    addr x3, \sig
    mov w4, \slot
    bl .Linvoke
.if (\slot == 30) || (\slot == 36) || (\slot == 116)
    cbz x0, .Lfailed
.endif
.endm
.macro constant field,sig
    mov x1, x27
    addr x2, \field
    addr x3, \sig
    jni 144                        /* GetStaticFieldID */
    cbz x0, .Lfailed
    mov x2, x0
    mov x1, x27
    jni 145                        /* GetStaticObjectField */
    cbz x0, .Lfailed
.endm

function aui_android_label
    cbz x0, .Linvalid
    cbz x1, .Linvalid
    cbz x2, .Linvalid
    cbz x3, .Linvalid
    cbz x4, .Linvalid
    ldr x5, [x1]
    cbz x5, .Linvalid
    ldp w6, w7, [x1, 8]
    ldr w8, [x1, 16]
    cmp w8, w6
    b.lt .Linvalid
    ldp w9, w10, [x2]
    ldp w11, w12, [x2, 8]
    ldr w13, [x4, 8]
    .irp reg,w6,w7,w11,w12,w13
        sub w14, \reg, 1
        cmp w14, 16384
        b.hs .Linvalid
    .endr
    /* Clip in signed 64 bits so even an offscreen INT_MAX origin is safe. */
    sxtw x9, w9
    sxtw x10, w10
    add x11, x11, x9
    add x12, x12, x10
    cmp x11, x6
    csel x11, x11, x6, lt
    cmp x12, x7
    csel x12, x12, x7, lt
    cmp x9, 0
    csel x6, x9, xzr, gt
    cmp x10, 0
    csel x7, x10, xzr, gt
    subs x11, x11, x6
    b.le .Linvalid
    subs x12, x12, x7
    b.le .Linvalid
    sub w9, w9, w6
    sub w10, w10, w7
    madd x6, x7, x8, x6
    add x5, x5, x6, lsl 2
    lsl x8, x8, 2
    ldr x0, [x0, 16]              /* ANativeActivity.env */
    cbz x0, .Linvalid
    sub sp, sp, 272
    stp x19, x20, [sp, 176]
    stp x21, x22, [sp, 192]
    stp x23, x24, [sp, 208]
    stp x25, x26, [sp, 224]
    stp x27, x28, [sp, 240]
    stp x29, x30, [sp, 256]
    add x29, sp, 256
    mov x19, x0
    ldr x20, [x19]
    mov x22, x4                   /* font */
    mov x23, x2                   /* original, unclipped bounds */
    str x3, [sp, 160]
    str wzr, [sp, 92]             /* status */
    stp x5, x8, [sp, 96]          /* first native pixel, stride in bytes */
    stp w11, w12, [sp, 112]       /* clipped width and height */
    stp w9, w10, [sp, 120]        /* original origin relative to bitmap */
    str xzr, [sp, 136]            /* owned Bitmap */
    mov w1, 32
    raw 19                         /* PushLocalFrame */
    cbnz w0, .LnoFrame

    ldr x1, [sp, 160]
#ifdef AULC_BMP_LABELS
    /* Only the Aulc keypad's built-in BMP strings reach this path.
     * They contain neither NUL nor supplementary code points. */
    jni 167                         /* NewStringUTF */
    cbz x0, .Lfailed
#else
    bl .Lstring
#endif
    mov x21, x0
    klass TextPaint
    mov w1, 129                    /* ANTI_ALIAS | SUBPIXEL_TEXT */
    str x1, [sp]
    method x27,init,intVoid,30
    mov x24, x0
    ldr w1, [x22, 16]
    str x1, [sp]
    method x24,setColor,intVoid
    ldr w1, [x22, 8]
    scvtf s0, w1
    str s0, [sp]
    method x24,setTextSize,floatVoid
#ifdef AULC_BMP_LABELS
    ldr w1, [x22, 12]
    cmp w1, 600
    b.lt .Lposition
    mov w1, 1
    str x1, [sp]
    method x24,setFakeBoldText,boolVoid
#else
    ldr x1, [x22]
    cbnz x1, 1f
    ldr w2, [x22, 12]
    cmp w2, 600
    b.lt .Lshape
    mov x0, xzr
    b 2f
1:  bl .Lstring
2:  ldr w1, [x22, 12]
    cmp w1, 600
    cset w1, ge
    stp x0, x1, [sp]
    klass Typeface
    method x27,create,faceCtor,116
    str x0, [sp]
    klass TextPaint
    method x24,setTypeface,faceResult,36
.Lshape:
    ldr w1, [x22, 20]
    tbz w1, 2, .Lposition
    klass Truncate
    constant END,truncateField
    stp x21, x24, [sp]
    ldr w1, [x23, 8]
    scvtf s0, w1
    str s0, [sp, 16]
    str x0, [sp, 24]
    klass Utils
    method x27,ellipsize,ellipsisResult,116
    mov x21, x0
    klass Object
    method x21,toString,stringResult,36
    mov x21, x0
    klass TextPaint
#endif
.Lposition:
    ldr w1, [x22, 20]
    movi v0.2s, 0
    tst w1, 3
    b.eq 1f
    str x21, [sp]
    method x24,measureText,measureResult,57
    ldr w1, [x23, 8]
    scvtf s1, w1
    fsub s0, s1, s0
    ldr w1, [x22, 20]
    tbnz w1, 1, 1f
    fmov s1, 0.5
    fmul s0, s0, s1
1:  ldr w1, [sp, 120]
    scvtf s1, w1
    fadd s0, s0, s1
    str s0, [sp, 152]
    method x24,ascent,floatResult,57
    str s0, [sp, 156]
    method x24,descent,floatResult,57
    ldr s1, [sp, 156]
    fadd s0, s0, s1
    ldr w1, [sp, 124]
    ldr w2, [x23, 12]
    add w1, w2, w1, lsl 1
    scvtf s1, w1
    fsub s0, s1, s0
    fmov s1, 0.5
    fmul s0, s0, s1               /* y + (height-ascent-descent)/2 */
    str s0, [sp, 156]

    klass Config
    constant ARGB_8888,configField
    str x0, [sp, 16]
    klass Bitmap
    mov x1, x27
    addr x2, recycle
    addr x3, voidResult
    jni 33
    cbz x0, .Lfailed
    str x0, [sp, 144]
    ldp w1, w2, [sp, 112]
    stp x1, x2, [sp]
    method x27,createBitmap,bitmapCtor,116
    str x0, [sp, 136]
    ldp w1, w2, [sp, 112]
    mul w1, w1, w2
    jni 179                        /* NewIntArray */
    cbz x0, .Lfailed
    str x0, [sp, 128]
    mov w25, 0
    bl .Lcopy
    bl .LpixelArgs
    ldr x1, [sp, 136]
    method x1,setPixels,pixelsVoid
    klass Canvas
    ldr x0, [sp, 136]
    str x0, [sp]
    method x27,init,canvasCtor,30
    mov x25, x0
    str x21, [sp]
    ldp w1, w2, [sp, 152]
    stp x1, x2, [sp, 8]
    str x24, [sp, 24]
    method x25,drawText,drawVoid
    klass Bitmap
    bl .LpixelArgs
    ldr x1, [sp, 136]
    method x1,getPixels,pixelsVoid
    mov w25, 2                     /* JNI_ABORT: Java array is read-only */
    bl .Lcopy
    mov w1, 1
    str w1, [sp, 92]
    b .Lcleanup

.LpixelArgs:
    ldr x1, [sp, 128]
    stp x1, xzr, [sp]
    ldp w2, w3, [sp, 112]
    stp x2, xzr, [sp, 16]
    stp xzr, x2, [sp, 32]
    str x3, [sp, 48]
    ret

/* Copy only the intersection, respecting native row padding. The critical
 * region contains no blocking work, JNI calls or allocation. */
.Lcopy:
    str x30, [sp, 56]
    ldr x1, [sp, 128]
    mov x2, xzr
    raw 222                        /* GetPrimitiveArrayCritical */
    cbz x0, .Lfailed
    mov x2, x0
    ldp x3, x4, [sp, 96]
    ldp w5, w6, [sp, 112]
    mov x7, x2
1:  cmp w25, 0
    csel x8, x3, x7, eq
    csel x9, x7, x3, eq
    mov w10, w5
2:  cmp w10, 4
    b.lo 3f
    ldr q0, [x8], 16
    str q0, [x9], 16
    sub w10, w10, 4
    b 2b
3:  cbz w10, 5f
4:  ldr w11, [x8], 4
    str w11, [x9], 4
    subs w10, w10, 1
    b.ne 4b
5:  add x3, x3, x4
    add x7, x7, x5, lsl 2
    subs w6, w6, 1
    b.ne 1b
    ldr x1, [sp, 128]
    mov w3, w25
    raw 223                        /* ReleasePrimitiveArrayCritical */
    ldr x30, [sp, 56]
    ret

#ifndef AULC_BMP_LABELS
/* Decode a non-null UTF-8 byte sequence without using Modified UTF-8 for
 * user text. Both a label and its optional family can contain non-BMP text. */
.Lstring:
    str x30, [sp, 56]
    str x1, [sp, 160]
    mov w2, 0
1:  ldrb w3, [x1, x2]
    cbz w3, 2f
    adds w2, w2, 1
    b.vs .Lfailed
    b 1b
2:  str w2, [sp, 168]
    mov w1, w2
    jni 176
    cbz x0, .Lfailed
    str x0, [sp]
    mov x1, x0
    mov w2, 0
    ldr w3, [sp, 168]
    ldr x4, [sp, 160]
    jni 208
    addr x1, utf8
    jni 167
    cbz x0, .Lfailed
    str x0, [sp, 8]
    klass String
    method x27,init,bytesCtor,30
    ldr x30, [sp, 56]
    ret

#endif
/* x19 env, x20 table, x27 class. Keep the JNI float result across
 * ExceptionCheck as well as the integer or object result. */
.Linvoke:
    str x30, [sp, 80]
    stp x1, x4, [sp, 64]
    mov x1, x27
    cmp w4, 116
    b.eq 1f
    jni 33
    b 2f
1:  jni 113
2:  cbz x0, .Lfailed
    mov x2, x0
    ldp x1, x16, [sp, 64]
    mov x3, sp
    ldr x16, [x20, x16, lsl 3]
    bl .Lchecked
    ldr x30, [sp, 80]
    ret
.Lchecked:
    mov x28, x30
    mov x0, x19
    blr x16
    mov x26, x0
    str s0, [sp, 88]
    raw 228                        /* ExceptionCheck */
    tst w0, 255
    b.ne .Lfailed
    mov x0, x26
    ldr s0, [sp, 88]
    ret x28
.LnoFrame:
    raw 17
    b .Lreturn
.Lfailed:
    raw 17                         /* clear only this call's JNI error */
.Lcleanup:
    ldr x1, [sp, 136]
    cbz x1, 1f
    ldr x2, [sp, 144]
    mov x3, sp
    raw 63                         /* Bitmap.recycle() */
    raw 17
1:  mov x1, xzr
    raw 20                         /* PopLocalFrame */
.Lreturn:
    ldr w0, [sp, 92]
    ldp x19, x20, [sp, 176]
    ldp x21, x22, [sp, 192]
    ldp x23, x24, [sp, 208]
    ldp x25, x26, [sp, 224]
    ldp x27, x28, [sp, 240]
    ldp x29, x30, [sp, 256]
    add sp, sp, 272
    ret
.Linvalid:
    mov w0, 0
    ret
endfunc aui_android_label

.section .rodata.str1.1,"aMS",%progbits,1
.LTextPaint:      .asciz "android/text/TextPaint"
#ifdef AULC_BMP_LABELS
.LsetFakeBoldText: .asciz "setFakeBoldText"
.LboolVoid:        .asciz "(Z)V"
#else
.LTypeface:       .asciz "android/graphics/Typeface"
#endif
.LConfig:         .asciz "android/graphics/Bitmap$Config"
.LBitmap:         .asciz "android/graphics/Bitmap"
.LCanvas:         .asciz "android/graphics/Canvas"
#ifndef AULC_BMP_LABELS
.LUtils:          .asciz "android/text/TextUtils"
.LTruncate:       .asciz "android/text/TextUtils$TruncateAt"
.LString:         .asciz "java/lang/String"
.LObject:         .asciz "java/lang/Object"
.Lutf8:           .asciz "UTF-8"
#endif
.Linit:           .asciz "<init>"
.LsetColor:       .asciz "setColor"
.LsetTextSize:    .asciz "setTextSize"
#ifndef AULC_BMP_LABELS
.Lcreate:         .asciz "create"
.LsetTypeface:    .asciz "setTypeface"
.Lellipsize:      .asciz "ellipsize"
.LtoString:       .asciz "toString"
#endif
.LmeasureText:    .asciz "measureText"
.Lascent:         .asciz "ascent"
.Ldescent:        .asciz "descent"
.LcreateBitmap:   .asciz "createBitmap"
.LsetPixels:      .asciz "setPixels"
.LgetPixels:      .asciz "getPixels"
.Lrecycle:        .asciz "recycle"
.LdrawText:       .asciz "drawText"
.LARGB_8888:      .asciz "ARGB_8888"
#ifndef AULC_BMP_LABELS
.LEND:            .asciz "END"
#endif
.LvoidResult:     .asciz "()V"
.LintVoid:        .asciz "(I)V"
.LfloatVoid:      .asciz "(F)V"
.LfloatResult:    .asciz "()F"
#ifndef AULC_BMP_LABELS
.LstringResult:   .asciz "()Ljava/lang/String;"
.LbytesCtor:      .asciz "([BLjava/lang/String;)V"
#endif
.LcanvasCtor:     .asciz "(Landroid/graphics/Bitmap;)V"
.LmeasureResult:  .asciz "(Ljava/lang/String;)F"
.LpixelsVoid:     .asciz "([IIIIIII)V"
.LconfigField:    .asciz "Landroid/graphics/Bitmap$Config;"
#ifndef AULC_BMP_LABELS
.LtruncateField:  .asciz "Landroid/text/TextUtils$TruncateAt;"
.LfaceCtor:       .asciz "(Ljava/lang/String;I)Landroid/graphics/Typeface;"
.LfaceResult:     .asciz "(Landroid/graphics/Typeface;)Landroid/graphics/Typeface;"
#endif
.LbitmapCtor:     .asciz "(IILandroid/graphics/Bitmap$Config;)Landroid/graphics/Bitmap;"
.LdrawVoid:       .asciz "(Ljava/lang/String;FFLandroid/graphics/Paint;)V"
#ifndef AULC_BMP_LABELS
.LellipsisResult: .asciz "(Ljava/lang/CharSequence;Landroid/text/TextPaint;FLandroid/text/TextUtils$TruncateAt;)Ljava/lang/CharSequence;"
#endif
