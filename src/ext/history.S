.intel_syntax noprefix
#include "../abi.inc"
/* r12=ring r13=live r14=composition r15=staging rbp=slot ebx=command.
 * Copy only the initialized part of a buffer, including its terminator. */
.macro snapshot dst, src
    movdqu xmm0,[\src+12]
    movdqu [\dst+12],xmm0
    mov ecx,[\src+12]
    inc ecx
    mov rdi,[\dst]
    mov rsi,[\src]
    rep movsb
.endm
begin_aui aui_history
    mov r12,ARG1
    mov r13,ARG2
    mov r14,ARG3
    mov ebx,ARG4D
    test r12,r12
    jz .Lbad
    test r13,r13
    jz .Lbad
    test r14,r14
    jz .Lbad
    mov r15,[r12]
    test r15,r15
    jz .Lbad
    mov eax,[r12+8]
    test eax,eax
    jle .Lbad
    cmp [r12+12],eax
    jae .Lbad
    mov ecx,[r12+16]
    cmp ecx,eax
    ja .Lbad
    mov edx,eax
    sub edx,ecx
    cmp [r12+20],edx
    ja .Lbad
    shl rax,5
    add r15,rax
    mov edx,[r13+8]
    test edx,edx
    jle .Lbad
    cmp [r15+8],edx
    jne .Lbad
    cmp qword ptr [r15],0
    je .Lbad
    mov rdi,[r13]
    test rdi,rdi
    jz .Lbad
    mov eax,[r13+12]
    cmp eax,edx
    jae .Lbad
    cmp byte ptr [rdi+rax],0
    jne .Lbad
    mov ecx,[r14+16]
    test ecx,ecx
    jle .Lbad
    mov eax,[r12+28]
    cmp eax,ecx
    je 1f
    test eax,eax
    jnz .Lbad
    cmp ebx,1
    jne .Lbad
1:  cmp ebx,2
    sete al
    movzx eax,al
    cmp [r12+24],eax
    jne .Lbad
    cmp ebx,1
    jne .Lchoose
    mov [r12+28],ecx
    mov [r12+24],ebx
    snapshot r15,r13
    jmp .Lok
.Lchoose:
    mov eax,[r12+12]
    cmp ebx,3
    jne 1f
    cmp dword ptr [r12+16],0
    je .Lbad
    test eax,eax
    jnz 2f
    mov eax,[r12+8]
2:  dec eax
1:  mov r11d,eax
    shl rax,5
    mov rbp,[r12]
    add rbp,rax
    cmp [rbp+8],edx
    jne .Lbad
    cmp qword ptr [rbp],0
    je .Lbad
    cmp ebx,2
    jne .Lrestore
    mov dword ptr [r12+24],0
    mov ecx,[r13+12]
    cmp ecx,[r15+12]
    jne .Lrecord
    inc ecx
    mov rsi,[r15]
    repe cmpsb
    je .Lbad
.Lrecord:
    mov dword ptr [r12+20],0
    jmp .Lrotate
.Lrestore:
    cmp ebx,3
    je 1f
    cmp ebx,4
    jne .Lbad
    cmp dword ptr [r12+20],0
    je .Lbad
1:  cmp qword ptr [r14+8],-1
    je .Lbad
    mov rsi,[r14]
    test rsi,rsi
    jz .Lbad
    cmp dword ptr [r14+20],0
    jle .Lbad
    mov eax,[rbp+12]
    cmp eax,edx
    jae .Lbad
    mov rdi,[rbp]
    cmp byte ptr [rdi+rax],0
    jne .Lbad
    mov byte ptr [rsi],0
    mov qword ptr [r14+24],0
    mov dword ptr [r14+32],0
    inc qword ptr [r14+8]
    snapshot r15,r13
    snapshot r13,rbp
.Lrotate:
    movdqu xmm0,[rbp]
    movdqu xmm1,[rbp+16]
    movdqu xmm2,[r15]
    movdqu xmm3,[r15+16]
    movdqu [r15],xmm0
    movdqu [r15+16],xmm1
    movdqu [rbp],xmm2
    movdqu [rbp+16],xmm3
    cmp ebx,3
    jne 1f
    dec dword ptr [r12+16]
    inc dword ptr [r12+20]
    jmp .Lnext
1:  cmp ebx,4
    jne 2f
    dec dword ptr [r12+20]
2:  mov eax,[r12+8]
    cmp [r12+16],eax
    je 3f
    inc dword ptr [r12+16]
3:  inc r11d
    cmp r11d,eax
    jb .Lnext
    xor r11d,r11d
.Lnext:
    mov [r12+12],r11d
.Lok:
    mov eax,1
    jmp .Lend
.Lbad:
    xor eax,eax
.Lend:
    end_aui aui_history
