/* Linux x86-64 LP64. XVisualInfo stride 64; XRenderPictFormat alphaMask +30. */
.intel_syntax noprefix
#include "../abi.inc"
.section .rodata
.Lblur: .asciz "_KDE_NET_WM_BLUR_BEHIND_REGION"
.Lprefix: .ascii "_NET_WM_CM_S"

begin_aui aui_x11_argb_visual
    mov r12,rdi
    mov ebx,esi
    xor r13d,r13d
    lea rsi,[rsp+8]
    lea rdx,[rsp+12]
    call XRenderQueryExtension@PLT
    test eax,eax
    jz .Lvisual_done
    mov dword ptr [rsp],0
    mov [rsp+32],ebx
    mov dword ptr [rsp+36],32
    mov dword ptr [rsp+40],4
    mov rdi,r12
    mov esi,14
    lea rdx,[rsp+16]
    mov rcx,rsp
    call XGetVisualInfo@PLT
    test rax,rax
    jz .Lvisual_done
    mov r14,rax
    mov r15,rax
    mov ebx,[rsp]
.Lscan:
    test ebx,ebx
    jle .Lfree
    mov rdi,r12
    mov rsi,[r15]
    call XRenderFindVisualFormat@PLT
    test rax,rax
    jz .Lnext
    cmp dword ptr [rax+8],1
    jne .Lnext
    cmp word ptr [rax+30],255
    jne .Lnext
    mov r13,[r15]
    jmp .Lfree
.Lnext:
    add r15,64
    dec ebx
    jmp .Lscan
.Lfree:
    mov rdi,r14
    call XFree@PLT
.Lvisual_done:
    mov rax,r13
    end_aui aui_x11_argb_visual

begin_aui aui_x11_composited
    mov r12,rdi
    mov eax,esi
    test eax,eax
    js .Lno
    /* Append decimal screen number backwards, then prepend the 12-byte name. */
    lea rsi,[rsp+40]
    mov byte ptr [rsi],0
    mov ecx,10
1:  xor edx,edx
    div ecx
    add dl,48
    dec rsi
    mov [rsi],dl
    test eax,eax
    jnz 1b
    sub rsi,12
    mov rax,[rip+.Lprefix]
    mov [rsi],rax
    mov eax,[rip+.Lprefix+8]
    mov [rsi+8],eax
    mov edx,1
    call XInternAtom@PLT
    test rax,rax
    jz .Lno
    mov rdi,r12
    mov rsi,rax
    call XGetSelectionOwner@PLT
    test rax,rax
    setne al
    movzx eax,al
    jmp .Lcomp_done
.Lno:
    xor eax,eax
.Lcomp_done:
    end_aui aui_x11_composited

begin_aui aui_x11_blur_available
    mov r12,rdi
    mov ebx,esi
    call aui_x11_composited
    test eax,eax
    jz .Lmissing
    mov rdi,r12
    lea rsi,[rip+.Lblur]
    mov edx,1
    call XInternAtom@PLT
    test rax,rax
    jz .Lmissing
    mov r13,rax
    mov rdi,r12
    mov esi,ebx
    call XRootWindow@PLT
    mov rsi,rax
    mov rdi,r12
    mov rdx,r13
    xor ecx,ecx
    xor r8d,r8d
    xor r9d,r9d
    /* Arguments 7..12: AnyPropertyType and five output pointers. */
    mov qword ptr [rsp],0
    mov qword ptr [rsp+48],0
    mov qword ptr [rsp+80],0
    lea rax,[rsp+48]
    mov ecx,1
1:  mov [rsp+rcx*8],rax
    add rax,8
    inc ecx
    cmp ecx,6
    jb 1b
    xor ecx,ecx
    call XGetWindowProperty@PLT
    mov ebx,eax
    mov rdi,[rsp+80]
    test rdi,rdi
    jz 2f
    call XFree@PLT
2:  test ebx,ebx
    jnz .Lmissing
    xor eax,eax
    cmp qword ptr [rsp+48],0
    setne al
    jmp .Lquery_done
.Lmissing:
    xor eax,eax
.Lquery_done:
    end_aui aui_x11_blur_available

begin_aui aui_x11_set_blur
    mov r12,rdi
    mov r13,rsi
    movsxd rax,edx
    mov [rsp+16],rax
    movsxd rax,ecx
    mov [rsp+24],rax
    mov eax,r8d
    mov [rsp+32],rax
    mov eax,r9d
    mov [rsp+40],rax
    lea rsi,[rip+.Lblur]
    xor edx,edx
    call XInternAtom@PLT
    mov rdi,r12
    mov rsi,r13
    mov rdx,rax
    cmp qword ptr [rsp+32],0
    je 1f
    cmp qword ptr [rsp+40],0
    je 1f
    mov ecx,6
    mov r8d,32
    xor r9d,r9d
    lea rax,[rsp+16]
    mov [rsp],rax
    mov qword ptr [rsp+8],4
    call XChangeProperty@PLT
    jmp 2f
1:  call XDeleteProperty@PLT
2:  end_aui aui_x11_set_blur
