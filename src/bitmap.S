/* Caller-owned 1-bit glyphs. No font files, allocation or external calls. */
.intel_syntax noprefix
#include "abi.inc"
begin_aui aui_bitmap_text
    mov r12,ARG1
    mov r13,ARG2
    mov r14,ARG3
    mov r15,ARG4
    xor ebp,ebp
    test r12,r12
    jz .Ldone
    test r13,r13
    jz .Ldone
    test r14,r14
    jz .Ldone
    test r15,r15
    jz .Ldone
    cmp qword ptr [r12],0
    je .Ldone
    cmp qword ptr [r15],0
    je .Ldone
    mov eax,[r15+8]
    dec eax
    cmp eax,31
    ja .Ldone
    mov eax,[r15+12]
    dec eax
    cmp eax,16383
    ja .Ldone
    mov eax,[r15+20]
    dec eax
    cmp eax,255
    ja .Ldone
    cmp dword ptr [r15+16],255
    ja .Ldone
    cmp dword ptr [r15+24],0
    jle .Ldone
    movsxd r8,dword ptr [r12+8]
    movsxd r9,dword ptr [r12+12]
    movsxd r10,dword ptr [r12+16]
    cmp r10,r8
    jl .Ldone
    movsxd rbx,dword ptr [r13]
    movsxd r11,dword ptr [r13+4]
    movsxd rax,dword ptr [r13+8]
    test rax,rax
    jle .Ldone
    add rax,rbx
    cmp rax,r8
    cmovl r8,rax
    movsxd rax,dword ptr [r13+12]
    test rax,rax
    jle .Ldone
    add rax,r11
    cmp rax,r9
    cmovl r9,rax
    test r8,r8
    jle .Ldone
    test r9,r9
    jle .Ldone
.Lglyph:
    cmp rbx,r8
    jge .Ldone
    movzx eax,byte ptr [r14+rbp]
    test eax,eax
    jz .Ldone
    sub eax,[r15+16]
    cmp eax,[r15+20]
    jae .Lnext
    imul eax,[r15+12]
    mov r13,[r15]
    lea r13,[r13+rax*4]
    xor esi,esi
.Lrow:
    lea rdi,[r11+rsi]
    cmp rdi,r9
    jge .Lnext
    test rdi,rdi
    js .Lskip
    imul rdi,r10
    mov edx,[r13+rsi*4]
    xor ecx,ecx
.Lbit:
    test edx,edx
    jz .Lskip
    lea rax,[rbx+rcx]
    cmp rax,r8
    jge .Lskip
    test rax,rax
    js .Lshift
    test dl,1
    jz .Lshift
    add rax,rdi
    mov [rsp],rdx
    mov rdx,[r12]
    mov [rsp+8],rcx
    mov ecx,[r15+28]
    mov [rdx+rax*4],ecx
    mov rcx,[rsp+8]
    mov rdx,[rsp]
.Lshift:
    shr edx,1
    inc ecx
    cmp ecx,[r15+8]
    jb .Lbit
.Lskip:
    inc esi
    cmp esi,[r15+12]
    jb .Lrow
.Lnext:
    mov eax,[r15+24]
    add rbx,rax
    inc ebp
    cmp ebp,0x7fffffff
    jb .Lglyph
.Ldone:
    mov eax,ebp
    end_aui aui_bitmap_text
