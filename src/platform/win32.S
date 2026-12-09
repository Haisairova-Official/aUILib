/* Win64 ABI. The 32-byte home area and extra registry arguments occupy
 * rsp+0..55. All state lives above them. No CRT or window ownership. */
.intel_syntax noprefix
#include "../abi.inc"
#ifdef _WIN32
.section .rdata,"dr"
#else
.section .rodata
#endif
.p2align 1
/* Software\Microsoft\Windows\CurrentVersion\Themes\Personalize */
.Lpath:
    .short 83,111,102,116,119,97,114,101,92,77,105,99,114,111,115,111
    .short 102,116,92,87,105,110,100,111,119,115,92,67,117,114,114,101
    .short 110,116,86,101,114,115,105,111,110,92,84,104,101,109,101,115
    .short 92,80,101,114,115,111,110,97,108,105,122,101,0
/* EnableTransparency */
.Lvalue:
    .short 69,110,97,98,108,101,84,114,97,110,115,112,97,114,101,110
    .short 99,121,0
begin_aui aui_win32_can_blur
    mov dword ptr [rsp+56],0
    lea rcx,[rsp+56]
    call DwmIsCompositionEnabled
    test eax,eax
    js .Loff
    cmp dword ptr [rsp+56],0
    je .Loff
    pxor xmm0,xmm0
    movdqu [rsp+64],xmm0
    mov dword ptr [rsp+64],16
    mov ecx,0x42
    mov edx,16
    lea r8,[rsp+64]
    xor r9d,r9d
    call SystemParametersInfoW
    test eax,eax
    jz .Lregistry
    test byte ptr [rsp+68],1
    jnz .Loff
.Lregistry:
    mov dword ptr [rsp+80],1
    mov dword ptr [rsp+84],4
    mov qword ptr [rsp+32],0
    lea rax,[rsp+80]
    mov [rsp+40],rax
    lea rax,[rsp+84]
    mov [rsp+48],rax
    mov rcx,-2147483647
    lea rdx,[rip+.Lpath]
    lea r8,[rip+.Lvalue]
    mov r9d,16
    call RegGetValueW
    test eax,eax
    jnz .Lon
    cmp dword ptr [rsp+80],0
    je .Loff
.Lon:
    mov eax,1
    jmp .Lcan_done
.Loff:
    xor eax,eax
.Lcan_done:
    end_aui aui_win32_can_blur

begin_aui aui_win32_backdrop
    mov r12,rcx
    mov ebx,edx
    test r12,r12
    jz .Lfailed
    test ebx,ebx
    jz .Lrollback
    call aui_win32_can_blur
    test eax,eax
    jz .Lrollback
    mov dword ptr [rsp+40],3
    mov rcx,r12
    mov edx,38
    lea r8,[rsp+40]
    mov r9d,4
    call DwmSetWindowAttribute
    test eax,eax
    js .Lrollback
    pcmpeqd xmm0,xmm0
    movdqu [rsp+48],xmm0
    mov rcx,r12
    lea rdx,[rsp+48]
    call DwmExtendFrameIntoClientArea
    test eax,eax
    jns .Lok
.Lrollback:
    pxor xmm0,xmm0
    movdqu [rsp+48],xmm0
    mov rcx,r12
    lea rdx,[rsp+48]
    call DwmExtendFrameIntoClientArea
    mov ebp,eax
    mov dword ptr [rsp+40],1
    mov rcx,r12
    mov edx,38
    lea r8,[rsp+40]
    mov r9d,4
    call DwmSetWindowAttribute
    or eax,ebp
    js .Lfailed
    test ebx,ebx
    jnz .Lfailed
.Lok:
    mov eax,1
    jmp .Lbackdrop_done
.Lfailed:
    xor eax,eax
.Lbackdrop_done:
    end_aui aui_win32_backdrop
