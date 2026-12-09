.intel_syntax noprefix
#include "abi.inc"
/* Signed saturating arithmetic for steppers and list navigation. */
begin_aui aui_step
    movsxd r10,ARG2D
    movsxd r11,ARG3D
    movsxd rax,ARG4D
    movsxd rdx,dword ptr [ARG1]
    cmp r10,r11
    jg .Lsame
    add rax,rdx
    cmp rax,r10
    cmovl rax,r10
    cmp rax,r11
    cmovg rax,r11
    cmp eax,edx
    je .Lsame
    mov [ARG1],eax
    mov eax,1
    jmp .Lend
.Lsame:
    xor eax,eax
.Lend:
    end_aui aui_step
