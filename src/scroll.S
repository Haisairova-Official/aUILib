.intel_syntax noprefix
#include "abi.inc"
/* AuiScroll: content, page, position, capture (thumb=1, page=2), grab. */
begin_aui aui_scroll_range
    mov r12,ARG1
    mov eax,ARG2D
    mov r10d,ARG3D
    xor ecx,ecx
    test eax,eax
    cmovs eax,ecx
    test r10d,r10d
    cmovs r10d,ecx
    mov [r12],eax
    mov [r12+4],r10d
    cmp eax,r10d
    jg 1f
    mov [r12+12],ecx
1:  mov ARG1,r12
    xor ARG2D,ARG2D
    call aui_scroll_by
    end_aui aui_scroll_range

begin_aui aui_scroll_by
    mov r12,ARG1
    movsxd rax,ARG2D
    mov edx,[r12+8]
    add rax,rdx
    movsxd rdx,dword ptr [r12]
    mov ecx,[r12+4]
    sub rdx,rcx
    cmp rax,rdx
    cmovg rax,rdx
    xor edx,edx
    test rax,rax
    cmovs rax,rdx
    mov [r12+8],eax
    end_aui aui_scroll_by

begin_aui aui_scroll_thumb
    mov r12,ARG1
    mov r13,ARG2
    mov r14,ARG3
    movdqu xmm0,[r13]
    movdqu [r14],xmm0
    mov ebx,[r13+12]
    mov ecx,[r12]
    mov eax,[r12+4]
    cmp eax,ecx
    jge .Lhidden
    test ebx,ebx
    jle .Lhidden
    imul rax,rbx
    xor edx,edx
    div rcx
    mov edx,16
    cmp eax,edx
    cmovb eax,edx
    cmp eax,ebx
    cmova eax,ebx
    mov [r14+12],eax
    sub ebx,eax
    mov eax,[r12+8]
    imul rax,rbx
    sub ecx,[r12+4]
    xor edx,edx
    div rcx
    add [r14+4],eax
    jmp 1f
.Lhidden:
    mov dword ptr [r14+12],0
1:  end_aui aui_scroll_thumb

begin_aui aui_scroll_pointer
    mov r12,ARG1
    mov r13,ARG2
    mov ebx,ARG3D
    mov ebp,ARG4D
#ifdef _WIN32
    cmp dword ptr [rsp+208],0
#else
    test r8d,r8d
#endif
    jnz .Ldown
    xor eax,eax
    xchg eax,[r12+12]
    jmp .Lpointerdone
.Ldown:
    mov ARG1,r12
    mov ARG2,r13
    lea ARG3,[rsp+40]
    call aui_scroll_thumb
    cmp dword ptr [rsp+52],0
    je .Lmiss
    cmp dword ptr [r12+12],0
    je .Lpress
    cmp dword ptr [r12+12],1
    jne .Lhandled
    mov ecx,[r13+12]
    sub ecx,[rsp+52]
    jle .Lhandled
    movsxd rax,ebp
    movsxd rdx,dword ptr [r12+16]
    sub rax,rdx
    movsxd rdx,dword ptr [r13+4]
    sub rax,rdx
    xor edx,edx
    test rax,rax
    cmovs rax,rdx
    cmp rax,rcx
    cmovg rax,rcx
    mov edi,[r12]
    sub edi,[r12+4]
    imul rax,rdi
    div rcx
    mov [r12+8],eax
    jmp .Lhandled
.Lpress:
    sub ebx,[r13]
    cmp ebx,[r13+8]
    jae .Lmiss
    mov eax,ebp
    sub eax,[r13+4]
    cmp eax,[r13+12]
    jae .Lmiss
    sub ebp,[rsp+44]
    cmp ebp,[rsp+52]
    jae .Lpage
    mov [r12+16],ebp
    mov dword ptr [r12+12],1
    jmp .Lhandled
.Lpage:
    mov dword ptr [r12+12],2
    mov ARG1,r12
    mov ARG2D,[r12+4]
    test ebp,ebp
    jns 1f
    neg ARG2D
1:  call aui_scroll_by
.Lhandled:
    mov eax,1
    jmp .Lpointerdone
.Lmiss:
    xor eax,eax
.Lpointerdone:
    end_aui aui_scroll_pointer

#if !defined(AUI_SELECT) || defined(AUI_USE_SCROLLPAINT)
begin_aui aui_scroll_paint
    mov r12,ARG1
    mov r13,ARG2
    mov r14,ARG3
    mov r15,ARG4
    mov ARG1,r13
    mov ARG2,r14
    lea ARG3,[rsp+40]
    call aui_scroll_thumb
    cmp dword ptr [rsp+52],0
    je 2f
    mov ARG1,r12
    mov ARG2,r14
    mov ARG3D,[r14+8]
    shr ARG3D,1
    mov ARG4D,[r15+12]
    call aui_round
    mov ARG1,r12
    lea ARG2,[rsp+40]
    mov ARG3D,[r14+8]
    shr ARG3D,1
    mov ARG4D,[r15+16]
    cmp dword ptr [r13+12],0
    je 1f
    mov ARG4D,[r15+20]
1:  call aui_round
2:  end_aui aui_scroll_paint
#endif
