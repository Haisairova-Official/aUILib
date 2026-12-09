/* Shared AAPCS64 JNI templates. Each selected service owns its methods
 * and strings. x19=env, x20=vtable, x21=ANativeActivity*, x22=activity,
 * x23..25=C arguments, x27=class. One local-reference frame per call. */
.macro service_entry name,op
    function aui_android_\name
    mov w5, \op
    b .Lentry
    endfunc aui_android_\name
.endm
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
.macro klass name
    addr x1, \name
    jni 6
    cbz x0, .Lfailed
    mov x27, x0
.endm
.macro objclass object
    mov x1, \object
    jni 31
    cbz x0, .Lfailed
    mov x27, x0
.endm
.macro invoke receiver,name,sig,slot=63
    mov x1, \receiver
    addr x2, \name
    addr x3, \sig
    mov w4, \slot
    bl .Linvoke
.if (\slot == 30) || (\slot == 36) || (\slot == 116)
    cbz x0, .Lfailed
.endif
.endm
.macro literal label
    addr x1, \label
    jni 167
    cbz x0, .Lfailed
.endm
.macro service_start
    .text
    .p2align 2
.Lentry:
    sub sp, sp, 272
    stp x19, x20, [sp, 176]
    stp x21, x22, [sp, 192]
    stp x23, x24, [sp, 208]
    stp x25, x26, [sp, 224]
    stp x27, x28, [sp, 240]
    stp x29, x30, [sp, 256]
    add x29, sp, 256
    str x5, [sp, 88]            /* op + cleared nested-frame flag */
    str xzr, [sp, 96]            /* global ref to release on exit */
    mov x21, x0
    mov x23, x1
    mov x24, x2
    mov x25, x3
    cbz x21, .Linvalid
    ldp x19, x22, [x21, 16]
    cbz x19, .Linvalid
    cbz x22, .Linvalid
    ldr x20, [x19]
    mov w1, 32
    raw 19
    cbnz w0, .LnoFrame
    ldr w5, [sp, 88]
.endm
.macro service_helpers
.Linvoke:
    str x30, [sp, 80]
    stp x1, x4, [sp, 64]
    mov x1, x27
    cmp w4, 116
    b.hs 1f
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
    raw 228
    tst w0, 255
    b.ne .Lfailed
    mov x0, x26
    ret x28

/* Standard UTF-8, including non-BMP code points. Only ASCII literal
 * constants are passed to NewStringUTF. */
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
    literal utf8
    str x0, [sp, 8]
    klass String
    invoke x27, init, bytesCtor, 30
    ldr x30, [sp, 56]
    ret

.Lok:
    mov w0, 1
    b .Lpop
.LnoFrame:
    raw 17
    b .Linvalid
.Lfailed:
#ifdef AUI_SERVICE_PROBE
    raw 228
    tst w0, 255
    b.eq 3f
    raw 16
3:
#endif
    raw 17
#ifdef AUI_NESTED_JNI
    ldr w1, [sp, 92]
    cbz w1, 1f
    mov x1, xzr
    raw 20
1:
#endif
    bl .LerrorResult
.Lpop:
    str x0, [sp, 104]
    mov x1, xzr
    raw 20
    ldr x1, [sp, 96]
    cbz x1, 1f
    raw 22
1:  ldr x0, [sp, 104]
    b .Lreturn
.Linvalid:
    bl .LerrorResult
.Lreturn:
    ldp x19, x20, [sp, 176]
    ldp x21, x22, [sp, 192]
    ldp x23, x24, [sp, 208]
    ldp x25, x26, [sp, 224]
    ldp x27, x28, [sp, 240]
    ldp x29, x30, [sp, 256]
    add sp, sp, 272
    ret
    .section .rodata.str1.1,"aMS",%progbits,1
.LString:     .asciz "java/lang/String"
.Lutf8:       .asciz "UTF-8"
.Linit:       .asciz "<init>"
.LbytesCtor:  .asciz "([BLjava/lang/String;)V"
.endm
