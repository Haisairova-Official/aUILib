.intel_syntax noprefix
#include "abi.inc"
/* Swap axes and reuse all vertical clamping, paging and capture logic. */
begin_aui aui_hscroll_pointer
    movdqu xmm0,[ARG2]
    pshufd xmm0,xmm0,0xb1
    movdqu [rsp+48],xmm0
    lea ARG2,[rsp+48]
    xchg ARG3D,ARG4D
#ifdef _WIN32
    mov eax,[rsp+208]
    mov [rsp+32],eax
#endif
    call aui_scroll_pointer
    end_aui aui_hscroll_pointer
begin_aui aui_hscroll_paint
    mov r12,ARG1
    mov r13,ARG2
    mov r14,ARG3
    mov r15,ARG4
    movdqu xmm0,[r14]
    pshufd xmm0,xmm0,0xb1
    movdqu [rsp+48],xmm0
    mov ARG1,r13
    lea ARG2,[rsp+48]
    lea ARG3,[rsp+64]
    call aui_scroll_thumb
    cmp dword ptr [rsp+76],0
    je 2f
    movdqu xmm0,[rsp+64]
    pshufd xmm0,xmm0,0xb1
    movdqu [rsp+64],xmm0
    mov ARG1,r12
    mov ARG2,r14
    mov ARG3D,[r14+12]
    shr ARG3D,1
    mov ARG4D,[r15+12]
    call aui_round
    mov ARG1,r12
    lea ARG2,[rsp+64]
    mov ARG3D,[r14+12]
    shr ARG3D,1
    mov ARG4D,[r15+16]
    cmp dword ptr [r13+12],0
    je 1f
    mov ARG4D,[r15+20]
1:  call aui_round
2:  end_aui aui_hscroll_paint
