/* x86-64, SSE2. One scanline at a time, with coverage evaluated only
   for the fractional pixels on each circular edge. */
.intel_syntax noprefix
.text
.globl aui_round
#ifdef _WIN32
.seh_proc aui_round
#else
.type aui_round,@function
#endif

.macro save_reg reg
    push \reg
#ifdef _WIN32
    .seh_pushreg \reg
#else
    .cfi_adjust_cfa_offset 8
    .cfi_rel_offset \reg, 0
#endif
.endm

.macro restore_reg reg
    pop \reg
#ifndef _WIN32
    .cfi_adjust_cfa_offset -8
    .cfi_restore \reg
#endif
.endm

/* EAX = effective opacity. Precompute src*a+128 and 255-a.
   The high half of (weighted_sum+128)*257 rounds /255 exactly. */
.macro prepare_blend
    movd xmm1, eax
    pshuflw xmm1, xmm1, 0
    punpcklqdq xmm1, xmm1
    pcmpeqw xmm2, xmm2
    psrlw xmm2, 8
    psubw xmm2, xmm1
    pmullw xmm1, xmm5
    paddw xmm1, XMMWORD PTR [rip+.Lbias]
.endm

.macro blend op
    \op xmm0, [rdi]
    punpcklbw xmm0, xmm4
    pmullw xmm0, xmm2
    paddw xmm0, xmm1
    pmulhuw xmm0, xmm3
    packuswb xmm0, xmm0
    \op [rdi], xmm0
.endm

aui_round:
#ifndef _WIN32
    .cfi_startproc
#endif
    save_reg rbx
    save_reg rbp
    save_reg rsi
    save_reg rdi
    save_reg r12
    save_reg r13
    save_reg r14
    save_reg r15
    sub rsp, 24
#ifdef _WIN32
    .seh_stackalloc 24
    .seh_endprologue
    mov r10, rcx
    mov r11, rdx
    mov r14d, r8d
    mov r15d, r9d
#else
    .cfi_adjust_cfa_offset 24
    mov r10, rdi
    mov r11, rsi
    mov r14d, edx
    mov r15d, ecx
#endif
    test r10, r10
    jz .Ldone
    test r11, r11
    jz .Ldone
    mov r12, [r10]
    test r12, r12
    jz .Ldone
    mov r13d, [r11+8]
    mov ebp, [r11+12]
    test r13d, r13d
    jle .Ldone
    test ebp, ebp
    jle .Ldone
    mov r8d, [r10+8]
    mov r9d, [r10+12]
    test r8d, r8d
    jle .Ldone
    test r9d, r9d
    jle .Ldone
    mov eax, [r10+16]
    cmp eax, r8d
    jl .Ldone
    shl rax, 2
    mov [rsp], rax                      /* row pitch, bytes */

    /* Clip in rectangle-local coordinates, retaining original radii.
       ESI..R8D = visible columns, EBX..R9D = visible rows. */
    xor ecx, ecx
    movsxd rdx, DWORD PTR [r11]
    sub r8d, edx
    cmp r8d, r13d
    cmovg r8d, r13d
    lea r12, [r12+rdx*4]
    mov esi, edx
    neg esi
    cmovl esi, ecx
    cmp esi, r8d
    jge .Ldone

    mov edx, [r11+4]
    sub r9d, edx
    cmp r9d, ebp
    cmovg r9d, ebp
    mov ebx, edx
    neg ebx
    cmovl ebx, ecx
    cmp ebx, r9d
    jge .Ldone
    add edx, ebx
    imul rdx, rax
    add r12, rdx

    mov eax, r13d
    cmp eax, ebp
    cmovg eax, ebp
    shr eax, 1
    cmp r14d, eax
    cmovg r14d, eax
    test r14d, r14d
    cmovl r14d, ecx
    add r14d, r14d                     /* diameter */
    mov eax, r15d
    shr eax, 24
    jz .Ldone
    cvtsi2sd xmm0, eax
    mulsd xmm0, QWORD PTR [rip+.Lhalf]
    movsd QWORD PTR [rsp+8], xmm0
    pxor xmm4, xmm4
    movdqa xmm3, XMMWORD PTR [rip+.Lscale]
    mov eax, r15d
    or eax, 0xff000000
    movd xmm5, eax
    punpcklbw xmm5, xmm4
    punpcklqdq xmm5, xmm5

.Lrow:
    xor r10d, r10d
    mov eax, ebp
    sub eax, ebx
    dec eax
    cmp eax, ebx
    cmovg eax, ebx                     /* y distance from nearest edge */
    add eax, eax
    mov r11d, r14d
    sub r11d, eax
    jle .Lspan
    dec r11d
    imul r11d, r11d                    /* dy^2 in half-pixel units */

    /* Solve dx^2 + dy^2 <= (2*r-1)^2 for the solid span. */
    lea eax, [r14-1]
    imul eax, eax
    sub eax, r11d
    cvtsi2sd xmm0, eax
    sqrtsd xmm0, xmm0
    cvttsd2si eax, xmm0
    mov r10d, r14d
    sub r10d, eax
    shr r10d, 1
    mov [rsp+16], r10d

.Lfringe:
    dec r10d
    js .Lrestore_inset
    mov eax, r14d
    sub eax, r10d
    sub eax, r10d
    dec eax
    imul eax, eax
    add eax, r11d
    cvtsi2sd xmm0, eax
    sqrtsd xmm0, xmm0
    lea edx, [r14+1]
    cvtsi2sd xmm1, edx
    subsd xmm1, xmm0
    mulsd xmm1, QWORD PTR [rsp+8]      /* alpha * (r + .5 - distance) */
    addsd xmm1, QWORD PTR [rip+.Lhalf]
    cvttsd2si eax, xmm1
    test eax, eax
    jle .Lrestore_inset
    prepare_blend
    cmp r10d, esi
    jl .Lmirror
    cmp r10d, r8d
    jge .Lmirror
    lea rdi, [r12+r10*4]
    blend movd
.Lmirror:
    mov ecx, r13d
    sub ecx, r10d
    dec ecx
    cmp ecx, esi
    jl .Lfringe
    cmp ecx, r8d
    jge .Lfringe
    lea rdi, [r12+rcx*4]
    blend movd
    jmp .Lfringe

.Lrestore_inset:
    mov r10d, [rsp+16]
.Lspan:
    mov ecx, r13d
    sub ecx, r10d
    cmp ecx, r8d
    cmovg ecx, r8d
    cmp r10d, esi
    cmovl r10d, esi
    sub ecx, r10d
    jle .Lnext
    lea rdi, [r12+r10*4]
    mov eax, r15d
    shr eax, 24
    cmp eax, 255
    jne .Ltranslucent
    mov eax, r15d
    rep stosd
    jmp .Lnext

.Ltranslucent:
    prepare_blend
    shr ecx, 1
    jnc .Lpairs
    blend movd
    add rdi, 4
    test ecx, ecx
    jz .Lnext
.Lpairs:
    blend movq
    add rdi, 8
    dec ecx
    jnz .Lpairs
.Lnext:
    add r12, [rsp]
    inc ebx
    cmp ebx, r9d
    jl .Lrow
.Ldone:
    add rsp, 24
#ifndef _WIN32
    .cfi_adjust_cfa_offset -24
#endif
    restore_reg r15
    restore_reg r14
    restore_reg r13
    restore_reg r12
    restore_reg rdi
    restore_reg rsi
    restore_reg rbp
    restore_reg rbx
    ret
#ifdef _WIN32
.seh_endproc
.section .rdata,"dr"
#else
    .cfi_endproc
.size aui_round,.-aui_round
.section .rodata
#endif
.balign 16
.Lbias:
    .short 128,128,128,128,128,128,128,128
.Lscale:
    .short 257,257,257,257,257,257,257,257
.Lhalf:
    .double 0.5
#ifndef _WIN32
.section .note.GNU-stack,"",@progbits
#endif
