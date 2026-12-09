/* GAS, Intel syntax. Internal register convention shared by both ABIs.
 * The caller reserves the Win64 shadow area even on SysV. */
#ifdef _WIN32
#define ARG1 rcx
#define ARG2 rdx
#define ARG2D edx
#define ARG3 r8
#define ARG3D r8d
#define ARG4D r9d
#define ARG4 r9
#else
#define ARG1 rdi
#define ARG2 rsi
#define ARG2D esi
#define ARG3 rdx
#define ARG3D edx
#define ARG4D ecx
#define ARG4 rcx
#endif
.macro save_reg reg
    push \reg
#ifdef _WIN32
    .seh_pushreg \reg
#endif
.endm
.macro begin_aui name
#ifdef _WIN32
    .section .text$\name,"xr"
#else
    .section .text.\name,"ax",@progbits
#endif
    .p2align 4
    .globl \name
#ifdef _WIN32
    .seh_proc \name
#else
    .type \name, @function
#endif
\name:
    save_reg rbp
    save_reg rbx
    save_reg rsi
    save_reg rdi
    save_reg r12
    save_reg r13
    save_reg r14
    save_reg r15
    sub rsp, 104
#ifdef _WIN32
    .seh_stackalloc 104
    .seh_endprologue
#endif
.endm
.macro end_aui name
    add rsp, 104
    pop r15
    pop r14
    pop r13
    pop r12
    pop rdi
    pop rsi
    pop rbx
    pop rbp
    ret
#ifdef _WIN32
    .seh_endproc
#else
    .size \name, .-\name
#endif
.endm
#ifndef _WIN32
.section .note.GNU-stack,"",@progbits
#endif