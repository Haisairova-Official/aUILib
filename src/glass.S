.intel_syntax noprefix
#include "abi.inc"

/* Keep the source intact until the panel and its AA mask are complete.
 * Stack: outgoing args [0,40), local surface [40,64), rect [64,80),
 * corner [80], blur [84], tint [88]. */
begin_aui aui_glass
    mov r12, ARG1
    mov r13, ARG2
    mov [rsp+80], ARG3D
    mov [rsp+84], ARG4D
#ifdef _WIN32
    mov eax, [rsp+168+40]
    mov r14, [rsp+168+48]
    mov r15, [rsp+168+56]
#else
    mov eax, r8d
    mov r14, r9
    mov r15, [rsp+168+8]
#endif
    mov [rsp+88], eax
    test r12, r12
    jz .Lfail
    test r13, r13
    jz .Lfail
    test r14, r14
    jz .Lfail
    test r15, r15
    jz .Lfail
    cmp r14, r15
    je .Lfail
    mov rbp, [r12]
    test rbp, rbp
    jz .Lfail
    cmp rbp, r14
    je .Lfail
    cmp rbp, r15
    je .Lfail
    mov eax, [r12+8]
    cmp [r12+16], eax
    jl .Lfail
    dec eax
    cmp eax, 16383
    ja .Lfail
    mov eax, [r12+12]
    dec eax
    cmp eax, 16383
    ja .Lfail
    mov eax, [r13]
    mov edx, [r13+4]
    cmp eax, [r12+8]
    jae .Lfail
    cmp edx, [r12+12]
    jae .Lfail
    mov ebx, [r12+8]
    sub ebx, eax
    cmp [r13+8], ebx
    ja .Lfail
    mov ebx, [r12+12]
    sub ebx, edx
    cmp [r13+12], ebx
    ja .Lfail
    cmp DWORD PTR [r13+8], 0
    je .Lfail
    cmp DWORD PTR [r13+12], 0
    je .Lfail
    mov ebx, [r12+16]
    imul rdx, rbx
    add rdx, rax
    lea rbp, [rbp+rdx*4]
    sub ebx, [r13+8]
    shl rbx, 2
    mov rsi, rbp
    mov rdi, r14
    mov edx, [r13+12]
.Lrow:
    mov ecx, [r13+8]
    rep movsd
    add rsi, rbx
    dec edx
    jnz .Lrow

    /* Two passes soften the square kernel's edges. */
    mov DWORD PTR [rsp+92], 2
.Lblur:
    mov ARG1, r14
    mov ARG2, r15
    mov ARG3D, [r13+8]
    mov ARG4D, [r13+12]
#ifdef _WIN32
    mov eax, [rsp+84]
    mov [rsp+32], eax
#else
    mov r8d, [rsp+84]
#endif
    call aui_blur
    dec DWORD PTR [rsp+92]
    jnz .Lblur
    mov [rsp+40], r14
    mov rax, [r13+8]
    mov [rsp+48], rax
    mov [rsp+56], eax
    mov QWORD PTR [rsp+64], 0
    mov [rsp+72], rax
    lea ARG1, [rsp+40]
    lea ARG2, [rsp+64]
    xor ARG3D, ARG3D
    mov ARG4D, [rsp+88]
    call aui_round

    /* Reuse the blur workspace for an 8-bit coverage mask in the blue lane. */
    mov rdi, r15
    mov ecx, [r13+8]
    imul ecx, [r13+12]
    mov eax, 0xff000000
    rep stosd
    mov [rsp+40], r15
    lea ARG1, [rsp+40]
    lea ARG2, [rsp+64]
    mov ARG3D, [rsp+80]
    mov ARG4D, -1
    call aui_round

    pxor xmm5, xmm5
    mov eax, 255
    movd xmm4, eax
    pshuflw xmm4, xmm4, 0
    mov eax, 128
    movd xmm3, eax
    pshuflw xmm3, xmm3, 0
    mov edx, [r13+12]
.Lout:
    mov ecx, [r13+8]
.Lpixel:
    movzx eax, BYTE PTR [r15]
    test eax, eax
    jz .Lskip
    cmp eax, 255
    jne .Ledge
    mov eax, [r14]
    jmp .Lwrite
.Ledge:
    movd xmm0, [r14]
    movd xmm1, [rbp]
    punpcklbw xmm0, xmm5
    punpcklbw xmm1, xmm5
    movd xmm2, eax
    pshuflw xmm2, xmm2, 0
    pmullw xmm0, xmm2
    pxor xmm2, xmm4
    pmullw xmm1, xmm2
    paddw xmm0, xmm1
    paddw xmm0, xmm3
    movdqa xmm1, xmm0
    psrlw xmm1, 8
    paddw xmm0, xmm1
    psrlw xmm0, 8
    packuswb xmm0, xmm5
    movd eax, xmm0
.Lwrite:
    mov [rbp], eax
.Lskip:
    add rbp, 4
    add r14, 4
    add r15, 4
    dec ecx
    jnz .Lpixel
    add rbp, rbx
    dec edx
    jnz .Lout
    mov eax, 1
    jmp .Ldone
.Lfail:
    xor eax, eax
.Ldone:
end_aui aui_glass