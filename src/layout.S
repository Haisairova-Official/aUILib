.intel_syntax noprefix
#include "abi.inc"
#if !defined(AUI_SELECT) || defined(AUI_USE_BOX)
/* Two passes keep a failed resize atomic. The remainder is distributed
 * against the remaining weight, so no rounding pixels are lost. */
begin_aui aui_box
    mov r12,ARG1
    mov r13,ARG2
    mov ebx,ARG3D
    lea eax,[rbx-1]
    cmp eax,16383
    ja .Lbad
    mov ebp,[r12+16]
    cmp ebp,16384
    ja .Lbad
    imul eax,ebp
    mov edi,[r12+20]
    cmp edi,1
    ja .Lbad
    mov r14d,[r12+rdi*4+8]
    cmp r14d,16384
    ja .Lbad
    sub r14d,eax
    js .Lbad
    mov rsi,r13
    mov ecx,ebx
    xor r15d,r15d
.Lmeasure:
    mov edx,[rsi]
    cmp edx,r14d
    ja .Lbad
    sub r14d,edx
    mov edx,[rsi+4]
    cmp edx,16384
    ja .Lbad
    add r15d,edx
    add rsi,24
    loop .Lmeasure
    mov esi,[r12+rdi*4]
.Lplace:
    movdqu xmm0,[r12]
    movdqu [r13+8],xmm0
    mov [r13+rdi*4+8],esi
    mov eax,[r13+4]
    test eax,eax
    jz 1f
    imul eax,r14d
    xor edx,edx
    div r15d
    sub r14d,eax
    sub r15d,[r13+4]
1:  add eax,[r13]
    mov [r13+rdi*4+16],eax
    add esi,eax
    add esi,ebp
    add r13,24
    dec ebx
    jnz .Lplace
    mov eax,1
    jmp .Lboxend
.Lbad:
    xor eax,eax
.Lboxend:
    end_aui aui_box
#endif
#if !defined(AUI_SELECT) || defined(AUI_USE_GRID)
begin_aui aui_grid_cell
    mov r12,ARG1
    mov eax,ARG2D
    mov r13,ARG3
    mov ebx,[r12+16]
    mov ebp,[r12+20]
    lea ecx,[rbx-1]
    cmp ecx,16383
    ja .Linvalid
    lea ecx,[rbp-1]
    cmp ecx,16383
    ja .Linvalid
    mov esi,[r12+24]
    cmp esi,16384
    ja .Linvalid
    xor edx,edx
    div ebx
    cmp eax,ebp
    jae .Linvalid
    mov [rsp+56],edx
    mov [rsp+60],eax
    xor edi,edi
.Laxis:
    mov ecx,[r12+rdi+16]
    mov eax,[r12+rdi+8]
    cmp eax,16384
    ja .Linvalid
    add eax,esi
    xor edx,edx
    div ecx
    cmp eax,esi
    jb .Linvalid
    mov r8d,[rsp+rdi+56]
    mov r9d,r8d
    imul r9d,eax
    cmp r8d,edx
    cmovae r8d,edx
    adc eax,0
    sub eax,esi
    add r9d,r8d
    add r9d,[r12+rdi]
    mov [rsp+rdi+40],r9d
    mov [rsp+rdi+48],eax
    add edi,4
    cmp edi,8
    jb .Laxis
    movdqu xmm0,[rsp+40]
    movdqu [r13],xmm0
    mov eax,1
    jmp .Lcellend
.Linvalid:
    xor eax,eax
.Lcellend:
    end_aui aui_grid_cell
#endif
