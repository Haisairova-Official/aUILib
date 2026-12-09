/* LP64D. Keep 64 bytes below locals for arguments on the stack. */
.section .note.GNU-stack,"",@progbits
#define B s0
#define N s1
#define U s2
#define V s3
#define W s4
#define Y s5
#define R a0
#define T t0
#define Z t1
#define SP sp
#define A0 a0
#define A1 a1
#define A2 a2
#define A3 a3
#define A4 a4
#define A5 a5
.macro frame
    addi sp,sp,-256
    sd s0,192(sp)
    sd s1,200(sp)
    sd s2,208(sp)
    sd s3,216(sp)
    sd s4,224(sp)
    sd s5,232(sp)
    sd ra,240(sp)
.endm
.macro done
    ld s0,192(sp)
    ld s1,200(sp)
    ld s2,208(sp)
    ld s3,216(sp)
    ld s4,224(sp)
    ld s5,232(sp)
    ld ra,240(sp)
    addi sp,sp,256
    ret
.endm
.macro in78 a,b
    mv \a,a6
    mv \b,a7
.endm
.macro in7 a
    mv \a,a6
.endm
.macro arg6 reg
    mv a6,\reg
.endm
.macro arg7 reg
    mv a7,\reg
.endm
.macro dbus_tail
    li t2,3000
    sd t2,0(sp)
    sd zero,8(sp)
    sd zero,16(sp)
    sd zero,24(sp)
.endm
.macro addr d,l
    lla \d,\l
.endm
.macro readp d,b,o=0
    ld \d,\o(\b)
.endm
.macro readi d,b,o=0
    lw \d,\o(\b)
.endm
.macro writei s,b,o=0
    sw \s,\o(\b)
.endm
.macro writep s,b,o=0
    sd \s,\o(\b)
.endm
.macro plus d,b,n
    addi \d,\b,\n
.endm
.macro sum d,b,s
    add \d,\b,\s
.endm
.macro diff d,b,s
    sub \d,\b,\s
.endm
.macro mask d,s,n
    andi \d,\s,\n
.endm
.macro bits d,n
    li t2,\n
    or \d,\d,t2
.endm
.macro bz a,l
    beqz \a,\l
.endm
.macro bnz a,l
    bnez \a,\l
.endm
.macro be a,b,l
    beq \a,\b,\l
.endm
.macro less a,b,l
    blt \a,\b,\l
.endm
.macro jump l
    j \l
.endm
.macro invoke fn
    call \fn
.endm
.macro callback fn
    jalr \fn
.endm
.macro realnum s
    fcvt.d.l fa0,\s
.endm
.macro flagtest a,b,l
    and t2,\a,\b
    beqz t2,\l
.endm
#include "../../../platform/atspi.inc"
