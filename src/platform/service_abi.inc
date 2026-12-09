/* Linux service calls. Native registers, six argument registers, six saved
 * registers, 64 bytes of aligned local storage. All services are optional. */
#if defined(__x86_64__)
.intel_syntax noprefix
#define P0 rdi
#define P1 rsi
#define P2 rdx
#define P3 rcx
#define P4 r8
#define P5 r9
#define V0 r12
#define V1 r13
#define V2 r14
#define V3 r15
#define V4 rbx
#define V5 rbp
#define RV rax
#define SP rsp
.macro enter_service name
    .section .text.\name,"ax",@progbits
    .type \name,@function
\name:
    push r12
    push r13
    push r14
    push r15
    push rbx
    push rbp
    sub rsp,72
.endm
.macro return_service
    add rsp,72
    pop rbp
    pop rbx
    pop r15
    pop r14
    pop r13
    pop r12
    ret
.endm
.macro moveq d,s
    mov \d,\s
.endm
.macro imm d,i
    mov \d,\i
.endm
.macro localaddr d,s
    lea \d,[rip+\s]
.endm
.macro plus d,s,n
    lea \d,[\s+\n]
.endm
.macro getq d,s,n
    mov \d,[\s+\n]
.endm
.macro putq v,s,n
    mov [\s+\n],\v
.endm
.macro getint d,s,n
    movsxd \d,dword ptr [\s+\n]
.endm
.macro putint v,s,n
    mov dword ptr [\s+\n],\v
.endm
.macro nz v,to
    test \v,\v
    jnz \to
.endm
.macro z v,to
    test \v,\v
    jz \to
.endm
.macro branch to
    jmp \to
.endm
.macro failneg to
    test eax,eax
    js \to
.endm
.macro faille to
    test eax,eax
    jle \to
.endm
.macro ifeq v,n,to
    cmp \v,\n
    je \to
.endm
.macro ifne v,n,to
    cmp \v,\n
    jne \to
.endm
.macro invoke f
    xor eax,eax
    call \f
.endm
.section .note.GNU-stack,"",@progbits
#elif defined(__aarch64__)
#define P0 x0
#define P1 x1
#define P2 x2
#define P3 x3
#define P4 x4
#define P5 x5
#define V0 x19
#define V1 x20
#define V2 x21
#define V3 x22
#define V4 x23
#define V5 x24
#define RV x0
#define SP sp
.macro enter_service name
    .section .text.\name,"ax",%progbits
    .type \name,%function
\name:
    stp x29,x30,[sp,-128]!
    stp x19,x20,[sp,16]
    stp x21,x22,[sp,32]
    stp x23,x24,[sp,48]
    sub sp,sp,64
.endm
.macro return_service
    add sp,sp,64
    ldp x19,x20,[sp,16]
    ldp x21,x22,[sp,32]
    ldp x23,x24,[sp,48]
    ldp x29,x30,[sp],128
    ret
.endm
.macro moveq d,s
    mov \d,\s
.endm
.macro imm d,i
    mov \d,\i
.endm
.macro localaddr d,s
    adrp \d,\s
    add \d,\d,:lo12:\s
.endm
.macro plus d,s,n
    add \d,\s,\n
.endm
.macro getq d,s,n
    ldr \d,[\s,\n]
.endm
.macro putq v,s,n
    str \v,[\s,\n]
.endm
.macro getint d,s,n
    ldrsw \d,[\s,\n]
.endm
.macro putint v,s,n
    mov w16,\v
    str w16,[\s,\n]
.endm
.macro nz v,to
    cbnz \v,\to
.endm
.macro z v,to
    cbz \v,\to
.endm
.macro branch to
    b \to
.endm
.macro failneg to
    tbnz w0,31,\to
.endm
.macro faille to
    cmp w0,0
    b.le \to
.endm
.macro ifeq v,n,to
    cmp \v,\n
    b.eq \to
.endm
.macro ifne v,n,to
    cmp \v,\n
    b.ne \to
.endm
.macro invoke f
    bl \f
.endm
.section .note.GNU-stack,"",%progbits
#else
#define P0 a0
#define P1 a1
#define P2 a2
#define P3 a3
#define P4 a4
#define P5 a5
#define V0 s0
#define V1 s1
#define V2 s2
#define V3 s3
#define V4 s4
#define V5 s5
#define RV a0
#define SP sp
.macro enter_service name
    .section .text.\name,"ax",@progbits
    .type \name,@function
\name:
    addi sp,sp,-128
    sd ra,64(sp)
    sd s0,72(sp)
    sd s1,80(sp)
    sd s2,88(sp)
    sd s3,96(sp)
    sd s4,104(sp)
    sd s5,112(sp)
.endm
.macro return_service
    ld ra,64(sp)
    ld s0,72(sp)
    ld s1,80(sp)
    ld s2,88(sp)
    ld s3,96(sp)
    ld s4,104(sp)
    ld s5,112(sp)
    addi sp,sp,128
    ret
.endm
.macro moveq d,s
    mv \d,\s
.endm
.macro imm d,i
    li \d,\i
.endm
.macro localaddr d,s
    lla \d,\s
.endm
.macro plus d,s,n
    addi \d,\s,\n
.endm
.macro getq d,s,n
    ld \d,\n(\s)
.endm
.macro putq v,s,n
    sd \v,\n(\s)
.endm
.macro getint d,s,n
    lw \d,\n(\s)
.endm
.macro putint v,s,n
    li t5,\v
    sw t5,\n(\s)
.endm
.macro nz v,to
    bnez \v,\to
.endm
.macro z v,to
    beqz \v,\to
.endm
.macro branch to
    j \to
.endm
.macro failneg to
    bltz a0,\to
.endm
.macro faille to
    blez a0,\to
.endm
.macro ifeq v,n,to
    li t5,\n
    beq \v,t5,\to
.endm
.macro ifne v,n,to
    li t5,\n
    bne \v,t5,\to
.endm
.macro invoke f
    call \f
.endm
.section .note.GNU-stack,"",@progbits
#endif
.macro result32 v,d,n
#if defined(__x86_64__)
    mov dword ptr [\d+\n],eax
#elif defined(__aarch64__)
    str w0,[\d,\n]
#else
    sw a0,\n(\d)
#endif
.endm
.macro nextbyte d
#if defined(__x86_64__)
    inc \d
#elif defined(__aarch64__)
    add \d,\d,1
#else
    addi \d,\d,1
#endif
.endm
.macro getbyte d,s
#if defined(__x86_64__)
    movzx \d,byte ptr [\s]
#elif defined(__aarch64__)
    ldrb w16,[\s]
    mov \d,x16
#else
    lbu \d,0(\s)
#endif
.endm
/* A C int result may leave the upper half of the return register dirty. */
.macro nonzero32 to
#if defined(__x86_64__)
    test eax,eax
    jnz \to
#elif defined(__aarch64__)
    cbnz w0,\to
#else
    bnez a0,\to
#endif
.endm
.macro zero32 to
#if defined(__x86_64__)
    test eax,eax
    jz \to
#elif defined(__aarch64__)
    cbz w0,\to
#else
    beqz a0,\to
#endif
.endm
