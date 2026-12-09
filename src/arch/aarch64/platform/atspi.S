/* AAPCS64. Call arguments beyond x7 use the bottom of the frame. */
.section .note.GNU-stack,"",%progbits
#define B x19
#define N x20
#define U x21
#define V x22
#define W x23
#define Y x24
#define R x0
#define T x9
#define Z x10
#define SP sp
#define A0 x0
#define A1 x1
#define A2 x2
#define A3 x3
#define A4 x4
#define A5 x5
.macro frame
    sub sp,sp,256
    stp x19,x20,[sp,192]
    stp x21,x22,[sp,208]
    stp x23,x24,[sp,224]
    stp x29,x30,[sp,240]
.endm
.macro done
    ldp x19,x20,[sp,192]
    ldp x21,x22,[sp,208]
    ldp x23,x24,[sp,224]
    ldp x29,x30,[sp,240]
    add sp,sp,256
    ret
.endm
.macro in78 a,b
    mov \a,x6
    mov \b,x7
.endm
.macro in7 a
    mov \a,x6
.endm
.macro arg6 reg
    mov x6,\reg
.endm
.macro arg7 reg
    mov x7,\reg
.endm
.macro dbus_tail
    mov x12,3000
    stp x12,xzr,[sp]
    stp xzr,xzr,[sp,16]
.endm
.macro mv d,s
    mov \d,\s
.endm
.macro li d,n
    mov \d,\n
.endm
.macro addr d,l
    adrp \d,\l
    add \d,\d,:lo12:\l
.endm
.macro readp d,b,o=0
    ldr \d,[\b,\o]
.endm
.macro readi d,b,o=0
    ldrsw \d,[\b,\o]
.endm
.macro writei s,b,o=0
    .ifc \s,x0
    str w0,[\b,\o]
    .else
    .ifc \s,x9
    str w9,[\b,\o]
    .else
    .ifc \s,x10
    str w10,[\b,\o]
    .else
    .error "sw requires R, T or Z"
    .endif
    .endif
    .endif
.endm
.macro writep s,b,o=0
    str \s,[\b,\o]
.endm
.macro plus d,b,n
    add \d,\b,\n
.endm
.macro sum d,b,s
    add \d,\b,\s
.endm
.macro diff d,b,s
    sub \d,\b,\s
.endm
.macro mask d,s,n
    and \d,\s,\n
.endm
.macro bits d,n
    orr \d,\d,\n
.endm
.macro bz a,l
    cbz \a,\l
.endm
.macro bnz a,l
    cbnz \a,\l
.endm
.macro be a,b,l
    cmp \a,\b
    b.eq \l
.endm
.macro less a,b,l
    cmp \a,\b
    b.lt \l
.endm
.macro jump l
    b \l
.endm
.macro invoke fn
    bl \fn
.endm
.macro callback fn
    blr \fn
.endm
.macro realnum s
    scvtf d0,\s
.endm
.macro flagtest a,b,l
    tst \a,\b
    b.eq \l
.endm
#include "../../../platform/atspi.inc"
