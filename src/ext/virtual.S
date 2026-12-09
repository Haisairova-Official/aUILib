.intel_syntax noprefix
#include "../abi.inc"
/* Layout uses 64-bit pixel arithmetic. No access to row contents. */
begin_aui aui_virtual_list
    mov r12,ARG1
    mov r13,ARG2
    test r12,r12
    jz .Lbad
    test r13,r13
    jz .Lbad
    mov r14d,[r13+16]            /* count */
    test r14d,r14d
    js .Lbad
    mov ebx,[r13+20]             /* pitch */
    lea eax,[rbx-1]
    cmp eax,16384
    jae .Lbad
    mov edi,[r13+24]             /* viewport */
    lea eax,[rdi-1]
    cmp eax,16384
    jae .Lbad
    test r14d,r14d
    jz .Lempty
    mov r15,[r13]
    test r15,r15
    jnz .Lselection
    mov rax,[r13+8]
    test rax,rax
    jz .Lbad
    lea rdx,[r14-1]
    add rax,rdx
    jc .Lbad
.Lselection:
    mov r10,[r12+8]
    test r10,r10
    jz 1f
    call .Llower
    cmp eax,r14d
    jae 1f
    cmp rdx,r10
    je 2f
1:  mov qword ptr [r12+8],0
    mov eax,-1
2:  mov [r12+44],eax
    mov rbp,r14
    imul rbp,rbx
    xor eax,eax
    sub rbp,rdi
    cmovs rbp,rax                /* maximum scroll */
    mov rsi,rbp
    cmp dword ptr [r12+20],0
    jne .Ldelta
    xor esi,esi
    mov r10,[r12]
    test r10,r10
    jz .Ldelta
    call .Llower
    imul rax,rbx
    xor ecx,ecx
    mov edx,[r12+16]
    test edx,edx
    cmovs edx,ecx
    lea ecx,[rbx-1]
    cmp edx,ecx
    cmova edx,ecx
    lea rsi,[rax+rdx]
    cmp rsi,rbp
    cmova rsi,rbp
.Ldelta:
    movsxd rax,dword ptr [r13+28]
    xor edx,edx
    add rsi,rax
    cmovs rsi,rdx
    cmp rsi,rbp
    cmova rsi,rbp
    setae dl
    mov [r12+20],edx
    mov rax,rsi
    xor edx,edx
    div rbx
    mov [r12+16],edx
    mov [r12+32],eax             /* visible_first */
    mov rcx,[r13+8]
    add rcx,rax
    test r15,r15
    jz 1f
    mov rcx,[r15+rax*8]
1:  mov [r12],rcx
    xor ecx,ecx
    sub eax,2
    cmovb eax,ecx
    mov [r12+24],eax
    mov r8d,eax                  /* fetch first */
    imul rax,rbx
    sub rax,rsi
    mov [r12+40],eax
    lea rax,[rsi+rdi]
    lea rax,[rax+rbx-1]
    xor edx,edx
    div rbx
    cmp rax,r14
    cmova rax,r14
    mov [r12+36],eax
    add rax,2
    cmp rax,r14
    cmova rax,r14
    mov [r12+28],eax
    sub eax,r8d
    jmp .Ldone
.Lempty:
    pxor xmm0,xmm0
    movups [r12],xmm0
    movups [r12+16],xmm0
    movups [r12+32],xmm0
    mov dword ptr [r12+20],1
    mov dword ptr [r12+44],-1
    xor eax,eax
    jmp .Ldone

/* r10 = unsigned ID. Return lower_bound index in rax and its ID in rdx
 * when in range. Midpoint addition is widened, including for INT_MAX rows. */
.Llower:
    xor eax,eax
    test r15,r15
    jnz .Lsparse
    mov rdx,[r13+8]
    cmp r10,rdx
    jbe .Lreturn
    mov rax,r10
    sub rax,rdx
    cmp rax,r14
    cmova rax,r14
    mov rdx,r10
    ret
.Lsparse:
    mov rcx,r14
1:  cmp rax,rcx
    jae 3f
    lea r8,[rax+rcx]
    shr r8,1
    cmp [r15+r8*8],r10
    jae 2f
    lea rax,[r8+1]
    jmp 1b
2:  mov rcx,r8
    jmp 1b
3:  cmp rax,r14
    je .Lreturn
    mov rdx,[r15+rax*8]
.Lreturn:
    ret
.Lbad:
    mov eax,-1
.Ldone:
    end_aui aui_virtual_list
