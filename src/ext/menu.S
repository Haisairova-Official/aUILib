/* Popup geometry and selection live in their own optional modules. This
 * adapter owns focus transfer, complete visible rows and pointer routing. */
.intel_syntax noprefix
#include "../abi.inc"
begin_aui aui_menu
    mov r12, ARG1
    mov r13, ARG2
    mov r14, ARG3
    mov r15, ARG4
    test r12, r12
    jz .Lignore
    test r13, r13
    jz .Lignore
    test r14, r14
    jz .Lignore
    test r15, r15
    jz .Lignore
    mov ebx, [r14]
    lea eax, [rbx+9]
    cmp eax, 8
    ja .Lignore
    cmp ebx, -5
    je .Lcancel
    cmp ebx, -8
    je .Lcancel
    cmp dword ptr [r12+8], 0
    jne .Lmeasure
    cmp ebx, -1
    je .Lmeasure
    cmp ebx, -7
    jne .Lignore
    mov eax, [r14+4]
    sub eax, [r13+16]
    cmp eax, [r13+24]
    jae .Lignore
    mov eax, [r14+8]
    sub eax, [r13+20]
    cmp eax, [r13+28]
    jae .Lignore
    mov ebx, -1

.Lmeasure:
    mov eax, [r13+40]
    lea ecx, [rax-1]
    cmp ecx, 63
    ja .Lcancel
    mov ecx, 64
    sub ecx, eax
    mov rbp, -1
    shr rbp, cl
    and rbp, [r13+32]             /* ignore enabled bits past count */
    jz .Lcancel
    mov ecx, [r13+44]
    lea edx, [rcx-1]
    cmp edx, 16383
    ja .Lcancel
    imul eax, ecx
    mov [rsp+44], eax
    mov eax, [r13+48]
    test eax, eax
    cmovz eax, [r13+24]
    dec eax
    cmp eax, 16383
    ja .Lcancel
    inc eax
    mov [rsp+40], eax
    cmp dword ptr [r13+52], 16384
    ja .Lcancel
    cmp dword ptr [r13+24], 16384
    ja .Lcancel
    cmp dword ptr [r13+28], 16384
    ja .Lcancel
    mov ARG1, r13
    lea ARG2, [r13+16]
    lea ARG3, [rsp+32]
    mov ARG4D, [r13+52]
    call aui_popup
    test eax, eax
    jz .Lcancel
    mov esi, eax
    mov eax, [rsp+44]
    xor edx, edx
    div dword ptr [r13+44]
    test eax, eax
    jz .Lcancel
    sub [rsp+44], edx
    test esi, esi
    jns 1f
    add [rsp+36], edx             /* clipped above: keep lower edge */
1:  mov [r12+36], eax
    movdqu xmm0, [rsp+32]
    movdqu [r12+16], xmm0
    cmp dword ptr [r12+8], 0
    jne 2f
    mov eax, [r15]
    mov [r12+12], eax
    mov dword ptr [r12+32], 0
2:  mov eax, [r13+56]
    mov [r15], eax
    cmp ebx, -4
    jl .Lrefresh
    mov ARG1, r12
    mov ARG2, rbp
    mov ARG3D, ebx
    call aui_select
    cmp dword ptr [r12+8], 0
    je .Lactivated
.Lrefresh:
    mov eax, [r12+4]
    cmp eax, 63
    ja 1f
    bt rbp, rax
    jc .Lreveal
1:  mov ARG1, r12
    mov ARG2, rbp
    mov ARG3D, -1
    call aui_select
    mov eax, [r12+4]

.Lreveal:
    mov ecx, [r13+40]
    sub ecx, [r12+36]
    mov edx, [r12+32]
    cmp edx, ecx
    cmova edx, ecx
    cmp edx, eax
    cmova edx, eax
    inc eax
    sub eax, [r12+36]
    cmp edx, eax
    cmovl edx, eax
    mov [r12+32], edx
    cmp ebx, -6
    je .Lpoint
    cmp ebx, -7
    jne .Lhandled
.Lpoint:
    mov eax, [r14+4]
    sub eax, [r12+16]
    cmp eax, [r12+24]
    jae .Loutside
    mov eax, [r14+8]
    sub eax, [r12+20]
    cmp eax, [r12+28]
    jae .Loutside
    xor edx, edx
    div dword ptr [r13+44]
    add eax, [r12+32]
    bt rbp, rax
    jnc .Lhandled
    cmp ebx, -7
    je 1f
    mov [r12+4], eax
    jmp .Lhandled
1:  mov ARG1, r12
    mov ARG2, rbp
    mov ARG3D, eax
    call aui_select
.Lactivated:
    mov eax, [r12]
    inc eax
    jmp .Lrestore
.Loutside:
    cmp ebx, -7
    jne .Lhandled
.Lcancel:
    cmp dword ptr [r12+8], 0
    je .Lignore
    mov ARG1, r12
    xor ARG2D, ARG2D
    mov ARG3D, -5
    call aui_select
    mov eax, -2
.Lrestore:
    mov ecx, [r12+12]
    mov [r15], ecx
    mov qword ptr [r12+32], 0
    jmp .Ldone
.Lhandled:
    mov eax, -1
    jmp .Ldone
.Lignore:
    xor eax, eax
.Ldone:
    end_aui aui_menu
