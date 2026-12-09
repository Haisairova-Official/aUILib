.intel_syntax noprefix
#include "abi.inc"
#if !defined(AUI_SELECT) || defined(AUI_USE_FOCUS)
begin_aui aui_focus_next
    mov r10,ARG1
    mov eax,ARG2D
    mov r11d,ARG3D
    test r10,r10
    jz .Lempty
    cmp eax,63
    jbe 1f
    xor eax,eax
    test r11d,r11d
    jnz 1f
    dec eax
1:  test r11d,r11d
    jnz .Lprev
    inc eax
    jmp .Lcheck
.Lprev:
    dec eax
.Lcheck:
    and eax,63
    bt r10,rax
    jnc 1b
    jmp .Lfound
.Lempty:
    mov eax,-1
.Lfound:
    end_aui aui_focus_next
#endif
#if !defined(AUI_SELECT) || defined(AUI_USE_HIT)
begin_aui aui_hit
    mov r12,ARG1
    mov eax,ARG2D
    mov r10d,ARG3D
    mov r11d,ARG4D
    test eax,eax
    jle .Lmiss
    mov rbx,rax
    shl rbx,4
    add rbx,r12
1:  sub rbx,16
    mov ecx,r10d
    sub ecx,[rbx]
    cmp ecx,[rbx+8]
    jae 2f
    mov ecx,r11d
    sub ecx,[rbx+4]
    cmp ecx,[rbx+12]
    jb .Lhitend
2:  dec eax
    jnz 1b
.Lmiss:
    xor eax,eax
.Lhitend:
    end_aui aui_hit
#endif
#if !defined(AUI_SELECT) || defined(AUI_USE_FRAME)
begin_aui aui_frame_hit
    mov r12,ARG1
    mov ebx,ARG2D
    mov ebp,ARG3D
    xor eax,eax
    cmp ebx,[r12]
    jae .Lend
    cmp ebp,[r12+4]
    jae .Lend
    mov ecx,[r12+8]
    mov edx,[r12]
    sub edx,ecx
    mov esi,[r12+4]
    sub esi,ecx
    mov eax,3
    cmp ebp,ecx
    jb .Ltop
    mov eax,7
    cmp ebp,esi
    jae .Lbottom
    mov eax,9
    cmp ebx,ecx
    jb .Lend
    mov eax,5
    cmp ebx,edx
    jae .Lend
    xor eax,eax
    cmp ebx,[r12+12]
    jae .Lend
    cmp ebp,[r12+16]
    setb al
    jmp .Lend
.Ltop:
    cmp ebx,ecx
    sbb eax,0
    cmp ebx,edx
    jb .Lend
    inc eax
    jmp .Lend
.Lbottom:
    cmp ebx,ecx
    adc eax,0
    cmp ebx,edx
    jb .Lend
    dec eax
.Lend:
    end_aui aui_frame_hit
#endif
#if !defined(AUI_SELECT) || defined(AUI_USE_CAPTION)
begin_aui aui_caption_layout
    mov r12,ARG1
    mov r13,ARG2
    movdqu xmm0,[r12]
    mov edx,[r12]
    mov eax,3
    mov ecx,eax
1:  sub edx,[r12+8]
    movdqu [r13],xmm0
    mov [r13],edx
    add r13,16
    loop 1b
    mov ecx,[r12+16]
    pxor xmm0,xmm0
    movdqu [r13],xmm0
    test ecx,ecx
    jle 2f
    sub edx,[r12+20]
    sub edx,ecx
    mov [r13],edx
    mov edx,[r12+4]
    mov [r13+4],edx
    mov [r13+8],ecx
    mov edx,[r12+12]
    mov [r13+12],edx
    inc eax
2:  end_aui aui_caption_layout
#endif
