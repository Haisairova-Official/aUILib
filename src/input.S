.intel_syntax noprefix
#include "abi.inc"

#if !defined(AUI_SELECT) || defined(AUI_USE_LEGACY)
/* Legacy ABI: supply a fifth argument of 96 without touching the caller's
 * stack. The SysV form can tail-call using its fifth integer register. */
.text
.globl aui_event
#ifdef _WIN32
.seh_proc aui_event
aui_event:
    sub rsp, 40
    .seh_stackalloc 40
    .seh_endprologue
    mov DWORD PTR [rsp+32], 96
    call aui_event_dpi
    add rsp, 40
    ret
.seh_endproc
#else
.type aui_event, @function
aui_event:
    mov r8d, 96
    jmp aui_event_dpi
.size aui_event, .-aui_event
#endif
#endif
/* AuiInput: hot, active, focus, down. Controls have a 24-byte stride.
 * A drag keeps capture through a leave event. Only a release over the
 * originating button activates it. The last control wins a hit test. */
begin_aui aui_event_dpi
    mov r12, ARG1
    mov r13, ARG2
    mov r14d, ARG3D
    mov r15, ARG4
#if !defined(AUI_SELECT) || defined(AUI_USE_SLIDER)
#ifdef _WIN32
    mov edi, [rsp+168+40]
#else
    mov edi, r8d
#endif
    mov eax, 48
    cmp edi, eax
    cmovl edi, eax
    mov eax, 768
    cmp edi, eax
    cmovg edi, eax
#endif
    test r12, r12
    jz .Lnone
    test r13, r13
    jz .Lempty
    test r14d, r14d
    jle .Lempty
    test r15, r15
    jz .Lnone
    mov ebp, [r15+12]
    test ebp, ebp
    jnz .Lkey
    mov ebx, r14d
.Lscan:
    imul r10, rbx, 24
    lea r10, [r13+r10-24]
    mov eax, [r15]
    sub eax, [r10]
    cmp eax, [r10+8]
    jge .Lnext
    test eax, eax
    js .Lnext
    mov eax, [r15+4]
    sub eax, [r10+4]
    cmp eax, [r10+12]
    jge .Lnext
    test eax, eax
    jns .Lhit
.Lnext:
    dec ebx
    jnz .Lscan
.Lhit:
    mov [r12], ebx
    cmp DWORD PTR [r15+8], 0
    je .Lup
    cmp DWORD PTR [r12+12], 0
    jne .Ldrag
    mov DWORD PTR [r12+12], 1
    mov [r12+4], ebx
    mov [r12+8], ebx
.Ldrag:
#if !defined(AUI_SELECT) || defined(AUI_USE_SLIDER)
    mov ebx, [r12+4]
    call .Lindex
    jne .Lnone
    cmp DWORD PTR [r10+16], 3
    jne .Lnone
    jmp .Lslide
#else
    jmp .Lnone
#endif
.Lup:
    mov DWORD PTR [r12+12], 0
    xor ebx, ebx
    xchg ebx, [r12+4]
    call .Lindex
    jne .Lnone
#if !defined(AUI_SELECT) || defined(AUI_USE_SLIDER)
    cmp DWORD PTR [r10+16], 3
    je .Lslide
#endif
    cmp ebx, [r12]
    jne .Lnone
    jmp .Lactivate
#if !defined(AUI_SELECT) || defined(AUI_USE_SLIDER)
.Lslide:
    /* Round the thumb radius once, then use it for both endpoints. */
    imul eax, edi, 9
    add eax, 48
    xor edx, edx
    mov ecx, 96
    div ecx
    mov edx, eax
    mov ecx, [r10+8]
    sub ecx, edx
    sub ecx, edx
    jle .Lnone
    mov eax, [r15]
    sub eax, [r10]
    sub eax, edx
    jle .Lzero
    cmp eax, ecx
    jge .Lmax
    imul eax, eax, 100
    mov edx, ecx
    shr edx, 1
    add eax, edx
    xor edx, edx
    div ecx
    jmp .Lstore
#endif
.Lkey:
    mov ebx, [r12+8]
    cmp ebp, 9
    je .Lforward
    cmp ebp, -9
    je .Lback
    call .Lindex
    jne .Lnone
#if !defined(AUI_SELECT) || defined(AUI_USE_SLIDER)
    cmp DWORD PTR [r10+16], 3
    jne .Lpress
    mov eax, [r10+20]
    cmp ebp, 37
    je .Ldec
    cmp ebp, 39
    jne .Lnone
    add eax, 5
    cmp eax, 100
    jl .Lstore
.Lmax:
    mov eax, 100
    jmp .Lstore
.Ldec:
    sub eax, 5
    jns .Lstore
.Lzero:
    xor eax, eax
.Lstore:
    cmp eax, [r10+20]
    je .Lnone
    mov [r10+20], eax
    jmp .Lchanged
#endif
.Lpress:
    cmp ebp, 13
    je .Lactivate
    cmp ebp, 32
    jne .Lnone
.Lactivate:
#if !defined(AUI_SELECT) || defined(AUI_USE_CHECKBOX)
    cmp DWORD PTR [r10+16],4
    jne 1f
    xor DWORD PTR [r10+20],1
    jmp .Lchanged
1:
#endif
#if !defined(AUI_SELECT) || defined(AUI_USE_RADIO)
    cmp DWORD PTR [r10+16],5
    jne .Lordinary
    cmp DWORD PTR [r10+20],0
    jne .Lnone
    mov r11,r10
.Lgroupstart:
    cmp r11,r13
    je .Lgroupclear
    cmp DWORD PTR [r11-8],5
    jne .Lgroupclear
    sub r11,24
    jmp .Lgroupstart
.Lgroupclear:
    imul rax,r14,24
    add rax,r13
1:  mov DWORD PTR [r11+20],0
    add r11,24
    cmp r11,rax
    jae 2f
    cmp DWORD PTR [r11+16],5
    je 1b
2:  mov DWORD PTR [r10+20],1
    jmp .Lchanged
.Lordinary:
#endif
    cmp DWORD PTR [r10+16], 1
    je .Lchanged
#if !defined(AUI_SELECT) || defined(AUI_USE_SWITCH)
    cmp DWORD PTR [r10+16], 2
    jne .Lnone
    xor DWORD PTR [r10+20], 1
#else
    jmp .Lnone
#endif
.Lchanged:
    mov eax, ebx
    jmp .Lend
.Lforward:
    inc ebx
    cmp ebx, r14d
    jbe .Lfocus
    mov ebx, 1
    jmp .Lfocus
.Lback:
    dec ebx
    test ebx, ebx
    cmovle ebx, r14d
.Lfocus:
    mov [r12+8], ebx
    mov DWORD PTR [r12], 0
    jmp .Lnone
.Lempty:
    pxor xmm0, xmm0
    movdqu [r12], xmm0
.Lnone:
    xor eax, eax
.Lend:
end_aui aui_event_dpi

/* Internal leaf: ZF=1 if a one-based index still names a control. */
.Lindex:
    lea eax, [rbx-1]
    cmp eax, r14d
    jae .Linvalid
    imul r10, rax, 24
    add r10, r13
    xor eax, eax
    ret
.Linvalid:
    or eax, -1
    ret
