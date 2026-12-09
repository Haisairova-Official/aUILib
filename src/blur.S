/* aui_blur(pixels, scratch, width, height, radius)
 * Two sliding box passes over tightly packed 32-bit pixels. Each channel is
 * averaged independently. Supply equally sized, disjoint buffers (max side
 * 16384). Use premultiplied pixels when the input includes transparency.
 */
.intel_syntax noprefix
.text
.globl aui_blur
#ifdef _WIN32
.seh_proc aui_blur
#else
.type aui_blur, @function
#endif
aui_blur:
#ifndef _WIN32
    .cfi_startproc
#endif
.macro save_gp reg
    push \reg
#ifdef _WIN32
    .seh_pushreg \reg
#else
    .cfi_adjust_cfa_offset 8
    .cfi_rel_offset \reg, 0
#endif
.endm
.macro restore_gp reg
    pop \reg
#ifndef _WIN32
    .cfi_adjust_cfa_offset -8
    .cfi_restore \reg
#endif
.endm
    save_gp rdi
    save_gp rsi
    save_gp rbx
    save_gp rbp
    save_gp r12
    save_gp r13
    save_gp r14
    save_gp r15
#ifdef _WIN32
    .seh_endprologue
    mov rdi, rcx
    mov rsi, rdx
    mov r12d, [rsp + 40 + 8*8]
    mov r8d, r8d
    mov r9d, r9d
#else
    mov r12d, r8d
    mov r8d, edx
    mov r9d, ecx
#endif
    test rdi, rdi
    jz .Ldone
    test rsi, rsi
    jz .Ldone
    cmp rdi, rsi
    je .Ldone
    lea eax, [r8 - 1]
    cmp eax, 16383
    ja .Ldone
    lea eax, [r9 - 1]
    cmp eax, 16383
    ja .Ldone
    test r12d, r12d
    jle .Ldone
    mov eax, 64
    cmp r12d, eax
    cmova r12d, eax

    /* n = 2r+1, reciprocal = ceil(2^16/n). Sums fit in u16 (129*255).
     * The high word of sum*reciprocal is either exact or one too large.
     * The sign of estimate*n - sum corrects that last unit, even for sums
     * above INT16_MAX, as the remainder is always in (-n,n). */
    pxor xmm5, xmm5
    lea ecx, [r12*2 + 1]
    movd xmm4, ecx
    pshuflw xmm4, xmm4, 0
    lea eax, [rcx + 65535]
    xor edx, edx
    div ecx
    movd xmm3, eax
    pshuflw xmm3, xmm3, 0

    mov r10d, 4                     /* byte step along a line */
    lea r11, [r8*4]                 /* byte step between lines */
    mov r14d, 2
.Lpass:
    mov r13d, r9d                   /* number of lines */
.Lline:
    lea rbp, [r8 - 1]
    imul rbp, r10
    add rbp, rdi                    /* last valid source pixel */
    mov rbx, rsi
    movd xmm2, [rdi]
    punpcklbw xmm2, xmm5
    lea ecx, [r12 + 1]
    movd xmm0, ecx
    pshuflw xmm0, xmm0, 0
    pmullw xmm2, xmm0               /* r + 1 copies of first pixel */
    mov rdx, rdi
    mov ecx, r12d
.Lseed:
    add rdx, r10
    cmp rdx, rbp
    cmova rdx, rbp
    movd xmm0, [rdx]
    punpcklbw xmm0, xmm5
    paddw xmm2, xmm0
    dec ecx
    jnz .Lseed
    mov rcx, r12
    imul rcx, r10
    mov rax, rdi
    sub rax, rcx                    /* unclamped outgoing pointer */
    mov ecx, r8d
.Lpixel:
    movdqa xmm0, xmm2
    pmulhuw xmm0, xmm3
    movdqa xmm1, xmm0
    pmullw xmm1, xmm4
    psubw xmm1, xmm2
    pcmpgtw xmm1, xmm5
    paddw xmm0, xmm1
    packuswb xmm0, xmm5
    movd [rbx], xmm0
    dec ecx
    jz .Lnext
    add rbx, r10
    add rdx, r10
    cmp rdx, rbp
    cmova rdx, rbp
    movd xmm1, [rdx]
    mov r15, rax
    cmp rax, rdi
    cmovl r15, rdi                  /* offset may cross address zero */
    movd xmm0, [r15]
    add rax, r10
    punpcklbw xmm1, xmm5
    punpcklbw xmm0, xmm5
    psubw xmm2, xmm0
    paddw xmm2, xmm1
    jmp .Lpixel
.Lnext:
    add rdi, r11
    add rsi, r11
    dec r13d
    jnz .Lline
    dec r14d
    jz .Ldone
    mov rax, r9
    imul rax, r11
    sub rdi, rax
    sub rsi, rax
    xchg rdi, rsi
    xchg r8, r9
    xchg r10, r11
    jmp .Lpass
.Ldone:
    restore_gp r15
    restore_gp r14
    restore_gp r13
    restore_gp r12
    restore_gp rbp
    restore_gp rbx
    restore_gp rsi
    restore_gp rdi
    ret
#ifdef _WIN32
    .seh_endproc
#else
    .cfi_endproc
    .size aui_blur, .-aui_blur
    .section .note.GNU-stack,"",@progbits
#endif
