.intel_syntax noprefix
#include "abi.inc"
begin_aui aui_edit_line_key
    mov r12,ARG1
    mov ebp,ARG2D
    mov r13d,ARG3D
    mov rsi,[r12]
    mov eax,[r12+16]
    mov edi,[r12+12]
    xor ebx,ebx
/* Scan only the current line prefix, counting UTF-8 leaders. */
.Lstart:
    test eax,eax
    jz .Latstart
    mov dl,[rsi+rax-1]
    cmp dl,10
    je .Latstart
    dec eax
    and dl,0xc0
    cmp dl,0x80
    je .Lstart
    inc ebx
    jmp .Lstart
.Latstart:
    cmp ebp,1
    je .Lmove
    cmp ebp,3
    jne .Lforward
    test eax,eax
    jz .Ldone
    dec eax
.Lprev:
    test eax,eax
    jz .Lcolumn
    cmp byte ptr [rsi+rax-1],10
    je .Lcolumn
    dec eax
    jmp .Lprev
.Lforward:
    mov eax,[r12+16]
1:  cmp eax,edi
    jae 2f
    cmp byte ptr [rsi+rax],10
    je 2f
    inc eax
    jmp 1b
2:  cmp ebp,2
    je .Lmove
    cmp ebp,4
    jne .Ldone
    cmp eax,edi
    jae .Ldone
    inc eax
.Lcolumn:
    test ebx,ebx
    jz .Lmove
    cmp eax,edi
    jae .Lmove
    cmp byte ptr [rsi+rax],10
    je .Lmove
    dec ebx
3:  inc eax
    mov dl,[rsi+rax]
    and dl,0xc0
    cmp dl,0x80
    je 3b
    jmp .Lcolumn
.Lmove:
    mov ARG1,r12
    mov ARG2D,eax
    mov ARG3D,r13d
    call aui_edit_move
.Ldone:
    end_aui aui_edit_line_key
