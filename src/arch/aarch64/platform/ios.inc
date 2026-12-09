/* Darwin AArch64. fp/lr form an Apple frame record. x18 stays reserved.
 * 80..175 hold callback payloads and temporary CoreGraphics values. */
.macro enter_ios
    stp x29, x30, [sp, -176]!
    mov x29, sp
    stp x19, x20, [sp, 16]
    stp x21, x22, [sp, 32]
    stp x23, x24, [sp, 48]
    stp x25, x26, [sp, 64]
    mov x19, x0
.endm
.macro leave_ios
    ldp x19, x20, [sp, 16]
    ldp x21, x22, [sp, 32]
    ldp x23, x24, [sp, 48]
    ldp x25, x26, [sp, 64]
    ldp x29, x30, [sp], 176
    ret
.endm
.macro local_addr reg, label
    adrp \reg, \label@PAGE
    add \reg, \reg, \label@PAGEOFF
.endm
.macro literal reg, name
    .section __TEXT,__cstring,cstring_literals
Lstring\@: .asciz "\name"
    .text
    local_addr \reg, Lstring\@
.endm
.macro get_class name
    literal x0, \name
    bl _objc_getClass
.endm
/* Set arguments only after selecting. sel_registerName may clobber every
 * argument register, including the HFA lanes used for CGRect. */
.macro select name
    literal x0, \name
    bl _sel_registerName
    mov x1, x0
.endm
.macro message name, dst=x19
    select \name
    mov x0, \dst
    bl _objc_msgSend
.endm
.macro method selector, imp, types, fail
    select \selector
    mov x0, x20
    local_addr x2, \imp
    local_addr x3, \types
    bl _class_addMethod
    cbz w0, \fail
.endm
.macro check_main fail
    cbz x19, \fail
    bl _pthread_main_np
    cbz w0, \fail
.endm
