.intel_syntax noprefix
#include "abi.inc"
/* One clipped glyph. Edges are relative to the physical button height. */
.macro stroke
    mov [rsp+64],edi
    mov [rsp+68],esi
    mov ARG1,r12
    lea ARG2,[rsp+40]
    xor ARG3D,ARG3D
    mov ARG4D,r14d
    call aui_round
    mov edi,[rsp+64]
    mov esi,[rsp+68]
.endm
begin_aui aui_caption_icon
    mov r12,ARG1
    mov r13,ARG2
    mov r15d,ARG3D
    mov r14d,ARG4D
    mov ebp,[r13+8]
    mov eax,[r13+12]
    cmp ebp,eax
    cmovg ebp,eax
    cmp ebp,8
    jl .Ldone
    mov ebx,ebp
    shr ebx,5
    jnz 1f
    inc ebx
1:  imul ebp,ebp,5
    shr ebp,5
    mov edi,[r13+8]
    shr edi,1
    add edi,[r13]
    mov esi,[r13+12]
    shr esi,1
    add esi,[r13+4]
    mov [rsp+52],ebx
    mov eax,edi
    sub eax,ebp
    mov [rsp+40],eax
    mov [rsp+44],esi
    lea eax,[rbp+rbp]
    mov [rsp+48],eax
    cmp r15d,1
    je .Lclose
    cmp r15d,2
    je .Lmax
    cmp r15d,3
    jne .Ldone
    stroke
    jmp .Ldone
.Lmax:
    sub [rsp+44],ebp
    stroke
    lea eax,[rsi+rbp]
    sub eax,ebx
    mov [rsp+44],eax
    stroke
    sub esi,ebp
    mov [rsp+44],esi
    mov [rsp+48],ebx
    add ebp,ebp
    mov [rsp+52],ebp
    stroke
    sub ebp,ebx
    add [rsp+40],ebp
    stroke
    jmp .Ldone
.Lclose:
    mov [rsp+48],ebx
    mov r15d,ebp
    neg r15d
1:  lea eax,[rsi+r15]
    mov [rsp+44],eax
    stroke
    mov eax,esi
    sub eax,r15d
    mov [rsp+44],eax
    stroke
    inc dword ptr [rsp+40]
    inc r15d
    cmp r15d,ebp
    jle 1b
.Ldone:
    end_aui aui_caption_icon
