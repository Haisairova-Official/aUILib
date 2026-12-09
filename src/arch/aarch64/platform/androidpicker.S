/* Android Storage Access Framework. The optional TreeActivity subclass
 * retains only the Android Uri, flags and numeric request state. */
#include "../abi.inc"
#include "../../../android/service.inc"
service_entry tree_open,0
service_entry tree_result,1
service_entry tree_cancel,2
service_entry tree_grant,3
.macro field name,slot,value=xzr,sig=integer
    addr x2, \name
    addr x3, \sig
    mov w4, \slot
    mov x5, \value
    bl .Lfield
.endm
service_start
    cmp w5, 3
    b.eq .Lgrant
    objclass x22
    ldr w5, [sp, 88]
    cmp w5, 1
    b.eq .Lresult
    field request,100
    ldr w5, [sp, 88]
    cbnz w5, .Lcancel
    sub w1, w23, 1
    cmp w1, 3
    b.hs .Lfailed
    cbnz w0, .Lidle
    field serial,100
    add w24, w0, 1
    and w24, w24, 0x3fff
    orr w24, w24, 0x4000
    literal treeAction
    str x0, [sp]
    klass Intent
    invoke x27, init, intentCtor, 30
    mov x25, x0
    orr w1, w23, 0xc0             /* request persistable + prefix grants */
    str x1, [sp]
    invoke x25, addFlags, addResult, 36
    objclass x22
    stp x25, x24, [sp]
    invoke x22, startActivityForResult, startSig
    field serial,109,x24
    field request,109,x24
    field flags,109,x23
    field uri,104,xzr,uriField
    mov w1, 1
    field state,109,x1
    b .Lok
.Lcancel:
    cbz w0, .Lidle
    mov w24, w0
    /* Retire the request first. A late callback cannot overwrite a newer
     * grant or turn a cancellation into a successful selection. */
    field request,109
    mov w1, 3
    field state,109,x1
    str x24, [sp]
    invoke x22, finishActivity, intVoid
    b .Lok
.Lidle:
    mov w0, 0
    b .Lpop

.Lresult:
    cbz x23, .Lfailed
    ldr w1, [x23, 8]
    tbnz w1, 31, .Lfailed
    stp wzr, wzr, [x23, 12]
    cbz w1, 1f
    ldr x2, [x23]
    cbz x2, .Lfailed
    strb wzr, [x2]
1:  field state,100
    cmp w0, 2
    b.ne .Lpop
    field flags,100
    str w0, [x23, 16]
    field uri,95,xzr,uriField
    cbz x0, .Lfailed
    mov x24, x0
    klass Uri
    invoke x24, toString, stringResult, 36
    mov x24, x0
    literal utf8
    str x0, [sp]
    klass String
    invoke x24, getBytes, bytesResult, 36
    mov x24, x0
    mov x1, x0
    jni 171                       /* GetArrayLength */
    str w0, [x23, 12]
    ldr w1, [x23, 8]
    cmp w0, w1
    b.hs 2f
    mov w25, w0
    mov x1, x24
    mov w2, 0
    mov w3, w25
    ldr x4, [x23]
    jni 200                       /* GetByteArrayRegion */
    ldr x1, [x23]
    strb wzr, [x1, x25]
2:  mov w0, 2
    b .Lpop

.Lgrant:
    cbz x23, .Lfailed
    sub w0, w24, 1
    cmp w0, 3
    b.hs .Lfailed
    cmp w25, 1
    b.hi .Lfailed
    addr x1, prefix
    mov x2, x23
1:  ldrb w3, [x1], 1
    cbz w3, 2f
    ldrb w4, [x2], 1
    cmp w3, w4
    b.ne .Lfailed
    b 1b
2:  mov x1, x23
    bl .Lstring
    str x0, [sp]
    klass Uri
    invoke x27, parse, parseSig, 116
    mov x23, x0
    str x23, [sp]
    klass Documents
    invoke x27, isTreeUri, isTreeSig, 119
    tst w0, 255
    b.eq .Lfailed
    klass Activity
    invoke x22, getContentResolver, resolverResult, 36
    mov x22, x0
    klass Resolver
    stp x23, x24, [sp]
    cbz w25, 3f
    invoke x22, takePersistableUriPermission, grantSig
    b .Lok
3:  invoke x22, releasePersistableUriPermission, grantSig
    b .Lok

.Lfield:
    str x30, [sp, 80]
    stp x4, x5, [sp, 64]
    mov x1, x27
    jni 94
    cbz x0, .Lfailed
    mov x1, x22
    mov x2, x0
    ldp x16, x3, [sp, 64]
    ldr x16, [x20, x16, lsl 3]
    bl .Lchecked
    ldr x30, [sp, 80]
    ret
.LerrorResult:
    ldr w1, [sp, 88]
    cmp w1, 3
    csetm w0, ne
    ret
service_helpers
.LActivity: .asciz "android/app/Activity"
.LIntent: .asciz "android/content/Intent"
.LUri: .asciz "android/net/Uri"
.LResolver: .asciz "android/content/ContentResolver"
.LtreeAction: .asciz "android.intent.action.OPEN_DOCUMENT_TREE"
.Lprefix: .asciz "content://"
.Lrequest: .asciz "request"
.Lserial: .asciz "serial"
.Lflags: .asciz "flags"
.Lstate: .asciz "state"
.Luri: .asciz "uri"
.Linteger: .asciz "I"
.LuriField: .asciz "Landroid/net/Uri;"
.LintentCtor: .asciz "(Ljava/lang/String;)V"
.LaddFlags: .asciz "addFlags"
.LaddResult: .asciz "(I)Landroid/content/Intent;"
.LstartActivityForResult: .asciz "startActivityForResult"
.LstartSig: .asciz "(Landroid/content/Intent;I)V"
.LfinishActivity: .asciz "finishActivity"
.LintVoid: .asciz "(I)V"
.LtoString: .asciz "toString"
.LstringResult: .asciz "()Ljava/lang/String;"
.LgetBytes: .asciz "getBytes"
.LbytesResult: .asciz "(Ljava/lang/String;)[B"
.Lparse: .asciz "parse"
.LparseSig: .asciz "(Ljava/lang/String;)Landroid/net/Uri;"
.LgetContentResolver: .asciz "getContentResolver"
.LresolverResult: .asciz "()Landroid/content/ContentResolver;"
.LtakePersistableUriPermission: .asciz "takePersistableUriPermission"
.LreleasePersistableUriPermission: .asciz "releasePersistableUriPermission"
.LgrantSig: .asciz "(Landroid/net/Uri;I)V"
.LDocuments: .asciz "android/provider/DocumentsContract"
.LisTreeUri: .asciz "isTreeUri"
.LisTreeSig: .asciz "(Landroid/net/Uri;)Z"
