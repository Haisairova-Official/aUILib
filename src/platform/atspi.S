/* Linux SysV. Slots 0..47 are outgoing args 7..12, 64..191 are local. */
.intel_syntax noprefix
.section .note.GNU-stack,"",@progbits
#define B r12
#define N r13
#define U r14
#define V r15
#define W rbx
#define Y rbp
#define R rax
#define T r10
#define Z r11
#define SP rsp
#define A0 rdi
#define A1 rsi
#define A2 rdx
#define A3 rcx
#define A4 r8
#define A5 r9
.macro frame
    push rbp
    push rbx
    push r12
    push r13
    push r14
    push r15
    sub rsp,200
.endm
.macro done
    add rsp,200
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    pop rbp
    ret
.endm
.macro in78 a,b
    mov \a,[rsp+256]
    mov \b,[rsp+264]
.endm
.macro in7 a
    mov \a,[rsp+256]
.endm
.macro arg6 reg
    mov [rsp],\reg
.endm
.macro arg7 reg
    mov [rsp+8],\reg
.endm
.macro dbus_tail
    mov qword ptr [rsp+16],3000
    mov qword ptr [rsp+24],0
    mov qword ptr [rsp+32],0
    mov qword ptr [rsp+40],0
.endm
.macro mv d,s
    mov \d,\s
.endm
.macro li d,n
    mov \d,\n
.endm
.macro addr d,l
    lea \d,[rip+\l]
.endm
.macro readp d,b,o=0
    mov \d,[\b+\o]
.endm
.macro readi d,b,o=0
    movsxd \d,dword ptr [\b+\o]
.endm
.macro writei s,b,o=0
    .ifc \s,rax
    mov [\b+\o],eax
    .else
    .ifc \s,r10
    mov [\b+\o],r10d
    .else
    .ifc \s,r11
    mov [\b+\o],r11d
    .else
    .error "sw requires R, T or Z"
    .endif
    .endif
    .endif
.endm
.macro writep s,b,o=0
    mov [\b+\o],\s
.endm
.macro plus d,b,n
    lea \d,[\b+\n]
.endm
.macro sum d,b,s
    lea \d,[\b+\s]
.endm
.macro diff d,b,s
    mov \d,\b
    sub \d,\s
.endm
.macro mask d,s,n
    mov \d,\s
    and \d,\n
.endm
.macro bits d,n
    or \d,\n
.endm
.macro bz a,l
    test \a,\a
    jz \l
.endm
.macro bnz a,l
    test \a,\a
    jnz \l
.endm
.macro be a,b,l
    cmp \a,\b
    je \l
.endm
.macro less a,b,l
    cmp \a,\b
    jl \l
.endm
.macro jump l
    jmp \l
.endm
.macro invoke fn
    xor eax,eax
    call \fn
.endm
.macro callback fn
    call \fn
.endm
.macro realnum s
    cvtsi2sd xmm0,\s
.endm
.macro flagtest a,b,l
    test \a,\b
    jz \l
.endm
#include "atspi.inc"
