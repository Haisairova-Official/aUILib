.intel_syntax noprefix
#include "../abi.inc"
/* Layout provides visual cells. Logical selection may have disjoint pieces. */
begin_aui aui_text_geometry
    mov r12,ARG1
    mov r13d,ARG2D
    mov r14,ARG3
    test r12,r12
    jz .Lbad
    test r13d,r13d
    jle .Lbad
    test r14,r14
    jz .Lbad
    mov eax,[r14]
    mov r8d,[r14+4]
    mov r9d,[r14+8]
    cmp eax,2
    je .Lhit
    mov r10d,[r14+12]
    mov r15,[r14+16]
    test r10d,r10d
    js .Lbad
    jz 1f
    test r15,r15
    jz .Lbad
1:  cmp eax,1
    je .Lmeasure
    cmp eax,3
    je .Lcaret
    cmp eax,4
    jne .Lbad
    xor ebx,ebx
    cmp r8d,r9d
    je .Lcount
    jl .Lselection
    xchg r8d,r9d
.Lselection:
    mov eax,[r12]
    mov edx,[r12+4]
    cmp eax,edx
    je 1f
    jl 2f
    xchg eax,edx
2:  cmp edx,r8d
    jle 1f
    cmp eax,r9d
    jge 1f
    cmp ebx,r10d
    jge 3f
    movdqu xmm0,[r12+8]
    movdqu [r15],xmm0
    add r15,16
3:  inc ebx
1:  add r12,24
    dec r13d
    jnz .Lselection
.Lcount:
    mov eax,ebx
    jmp .Lend
.Lcaret:
    xor ebx,ebx
1:  cmp r8d,[r12]
    je 2f
    cmp r8d,[r12+4]
    jne 4f
    mov eax,[r12+16]
    jmp 3f
2:  xor eax,eax
3:  add eax,[r12+8]
    mov ebx,1
    test r10d,r10d
    jz .Lcount
    mov [r15],eax
    mov ecx,[r12+12]
    mov [r15+4],ecx
    mov dword ptr [r15+8],1
    mov ecx,[r12+20]
    mov [r15+12],ecx
    test r9d,r9d
    jz .Lcount
4:  add r12,24
    dec r13d
    jnz 1b
    test ebx,ebx
    jnz .Lcount
    jmp .Lbad
.Lhit:
    movsxd r8,r8d
    mov r10,-1
    mov ebx,-1
1:  mov eax,r9d
    sub eax,[r12+12]
    cmp eax,[r12+20]
    jae 4f
    movsxd rdx,dword ptr [r12+8]
    sub rdx,r8
    /* A bidi boundary has two logical offsets at one pixel. Prefer the
     * cell under the pointer, even when the adjacent cell came first. */
    mov rax,rdx
    neg rax
    mov ecx,[r12+16]
    cmp rax,rcx
    jae 5f
    add eax,eax
    cmp eax,ecx
    mov ebx,[r12]
    cmovg ebx,[r12+4]
    jmp .Lcount
5:  mov rax,rdx
    neg rax
    cmovs rax,rdx
    cmp rax,r10
    jae 2f
    mov r10,rax
    mov ebx,[r12]
2:  movsxd rax,dword ptr [r12+16]
    add rdx,rax
    mov rax,rdx
    neg rax
    cmovs rax,rdx
    cmp rax,r10
    jae 4f
    mov r10,rax
    mov ebx,[r12+4]
4:  add r12,24
    dec r13d
    jnz 1b
    jmp .Lcount
.Lmeasure:
    mov ebx,1
    test r10d,r10d
    jz .Lcount
    mov r8d,[r12+8]
    mov r9d,[r12+12]
    mov r10d,r8d
    mov r11d,r9d
1:  mov eax,[r12+8]
    mov edx,[r12+12]
    cmp eax,r8d
    cmovl r8d,eax
    cmp edx,r9d
    cmovl r9d,edx
    add eax,[r12+16]
    add edx,[r12+20]
    cmp eax,r10d
    cmovg r10d,eax
    cmp edx,r11d
    cmovg r11d,edx
    add r12,24
    dec r13d
    jnz 1b
    sub r10d,r8d
    sub r11d,r9d
    mov [r15],r8d
    mov [r15+4],r9d
    mov [r15+8],r10d
    mov [r15+12],r11d
    jmp .Lcount
.Lbad:
    mov eax,-1
.Lend:
end_aui aui_text_geometry
