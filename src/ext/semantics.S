.intel_syntax noprefix
#include "../abi.inc"
/* Write only public fields before deciding whether value/selection are safe. */
begin_aui aui_semantic_snapshot
    mov r10, ARG1
    mov r11, ARG2
    xor eax,eax
    test r10,r10
    jz .Lend
    test r11,r11
    jz .Lend
    cmp dword ptr [r10],0
    jle .Lend
    mov ecx,[r10+8]
    dec ecx
    cmp ecx,7
    ja .Lend
    movdqu xmm0,[r10]
    movdqu xmm1,[r10+16]
    movdqu [r11],xmm0
    movdqu [r11+16],xmm1
    mov rcx,[r10+32]
    mov [r11+32],rcx
    test byte ptr [r10+12],1
    jnz .Lprivate
    mov rcx,[r10+40]
    mov [r11+40],rcx
    movdqu xmm0,[r10+48]
    movdqu [r11+48],xmm0
    jmp .Lok
.Lprivate:
    mov qword ptr [r11+40],0
    mov ecx,[r10+48]
    mov [r11+48],ecx
    mov qword ptr [r11+52],-1
    mov dword ptr [r11+60],0
.Lok:
    inc eax
.Lend:
end_aui aui_semantic_snapshot
