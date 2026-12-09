/* Android virtual accessibility children. No process-global activity.
 * Access lives in the app loader, not in NativeActivity's boot loader. */
#include "../abi.inc"
#include "android.inc"
#define AUI_NESTED_JNI 1
#include "../../../android/service.inc"

service_entry access_open,0
service_entry access_update,1
service_entry access_close,2
service_start
    cbz w5, .Lopen
    cbz x23, .Lfailed
    cmp w5, 1
    b.eq .Lupdate
    str x23, [sp, 96]
    objclass x23
    invoke x23, release, nothing
    b .Lok

.Lopen:
    objclass x22
    invoke x22, getLoader, loaderSig, 36
    mov x23, x0
    literal Access
    str x0, [sp]
    objclass x23
    invoke x23, loadClass, loadSig, 36
    mov x27, x0
    mov x1, x0
    addr x2, methods
    mov w3, 1
    jni 215                        /* RegisterNatives */
    cbnz w0, .Lfailed
    stp x22, x21, [sp]
    invoke x27, init, ctor, 30
    mov x1, x0
    jni 21
    cbz x0, .Lfailed
    str x0, [sp, 96]
    mov x23, x0
    invoke x23, install, nothing
    str xzr, [sp, 96]
    mov x0, x23
    b .Lpop

.Lupdate:
    tbnz w25, 31, .Lfailed
    cbz w25, 1f
    cbz x24, .Lfailed
1:  objclass x23
    str x27, [sp, 152]
    invoke x23, begin, nothing
    cbz w25, .Lcommit
    mov w1, 12
    jni 179                        /* NewIntArray */
    cbz x0, .Lfailed
    str x0, [sp, 112]
.Lnode:
    mov w1, 16
    jni 19                         /* bound per-node JNI reference churn */
    cbnz w0, .Lfailed
    mov w1, 1
    str w1, [sp, 92]
    ldp q0, q1, [x24]
    stp q0, q1, [sp]
    ldr w1, [x24, 48]
    str w1, [sp, 32]
    mov w1, -1
    stp w1, w1, [sp, 36]
    str wzr, [sp, 44]
    ldr w1, [x24, 12]
    tbnz w1, 0, 2f                 /* protected or hidden: never read value */
    tbnz w1, 4, 2f
    ldr w1, [x24, 60]
    str w1, [sp, 44]
    ldr x1, [x24, 40]
    cbz x1, 2f
    ldr w2, [x24, 52]
    bl .Lutf16Index
    str w0, [sp, 36]
    ldr w2, [x24, 56]
    bl .Lutf16Index
    str w0, [sp, 40]
2:  ldr x1, [sp, 112]
    mov w2, 0
    mov w3, 12
    mov x4, sp
    jni 211                        /* SetIntArrayRegion */
    stp xzr, xzr, [sp, 120]
    ldr w1, [x24, 12]
    tbnz w1, 4, 4f
    ldr x1, [x24, 32]
    cbz x1, 3f
    bl .Lstring
    str x0, [sp, 120]
3:  ldr w1, [x24, 12]
    tbnz w1, 0, 4f
    ldr x1, [x24, 40]
    cbz x1, 4f
    bl .Lstring
    str x0, [sp, 128]
4:  ldp x1, x2, [sp, 112]
    ldr x3, [sp, 128]
    stp x1, x2, [sp]
    str x3, [sp, 16]
    ldr x27, [sp, 152]
    invoke x23, item, itemSig, 39
    tst w0, 255
    b.eq .Lfailed
    mov x1, xzr
    raw 20
    str wzr, [sp, 92]
    add x24, x24, 64
    subs w25, w25, 1
    b.ne .Lnode
.Lcommit:
    invoke x23, commitName, nothing
    b .Lok

/* UTF-8 byte boundary to UTF-16 index. x1 remains the string base.
 * Reject split code points or offsets beyond NUL. */
.Lutf16Index:
    tbnz w2, 31, 4f
    mov w0, 0
    mov w3, 0
1:  ldrb w4, [x1, x3]
    cmp w3, w2
    b.eq 3f
    cbz w4, 4f
    add w3, w3, 1
    and w5, w4, 192
    cmp w5, 128
    b.eq 1b
    add w0, w0, 1
    cmp w4, 240
    cinc w0, w0, hs
    b 1b
3:  and w5, w4, 192
    cmp w5, 128
    b.ne 5f
4:  mov w0, -1
5:  ret
.LerrorResult:
    mov x0, xzr
    ret

/* Only the provider's synchronous UI-thread dispatch reaches here. */
.weak aui_android_event
.Ldispatch:
    cbz x2, 2f
    ldr x9, [x2, ACT_INSTANCE]
    cbz x9, 2f
    adrp x9, :got:aui_android_event
    ldr x9, [x9, :got_lo12:aui_android_event]
    cbz x9, 2f
    stp x19, x20, [sp, -48]!
    str x30, [sp, 16]
    stp w3, w4, [sp, 32]
    stp w5, wzr, [sp, 40]
    mov x19, x2
    mov x0, x2
    mov w1, 18
    add x2, sp, 32
    mov w3, 16
    blr x9
    mov w20, w0
    tbz w20, 1, 1f
    mov x0, x19
    bl aui_android_draw
1:  and w0, w20, 1
    ldr x30, [sp, 16]
    ldp x19, x20, [sp], 48
    ret
2:  mov w0, 0
    ret

.section .data.rel.ro,"aw"
.balign 8
.Lmethods: .quad .LdispatchName, .LdispatchSig, .Ldispatch
.text
service_helpers
.LAccess: .asciz "org.auilib.Access"
.LgetLoader: .asciz "getClassLoader"
.LloaderSig: .asciz "()Ljava/lang/ClassLoader;"
.LloadClass: .asciz "loadClass"
.LloadSig: .asciz "(Ljava/lang/String;)Ljava/lang/Class;"
.Lctor: .asciz "(Landroid/app/Activity;J)V"
.Linstall: .asciz "install"
.Lrelease: .asciz "release"
.Lbegin: .asciz "begin"
.Litem: .asciz "item"
.LitemSig: .asciz "([ILjava/lang/String;Ljava/lang/String;)Z"
.LcommitName: .asciz "commit"
.Lnothing: .asciz "()V"
.LdispatchName: .asciz "dispatch"
.LdispatchSig: .asciz "(JIII)Z"
