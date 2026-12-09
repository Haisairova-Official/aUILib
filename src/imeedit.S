/* Expand the current selection on a private AuiEdit snapshot. The existing
 * insertion path validates the entire commit before modifying its buffer. */
.intel_syntax noprefix
#include "abi.inc"
.equ CAP, 8
.equ LEN, 12
.equ CUR, 16
.equ ANC, 20
.equ TMP, 32                /* Leave Win64's shadow area free. */

.macro boundary index
    mov r8b,[r11+\index]
    and r8b,0xc0
    cmp r8b,0x80
    je .Lreject
.endm

begin_aui aui_edit_apply_ime
    mov r12,ARG1
    mov ebx,ARG2D
    mov ebp,ARG3D
    mov r13,ARG4
    test r12,r12
    jz .Lreject
    test r13,r13
    jz .Lreject
    mov r11,[r12]
    test r11,r11
    jz .Lreject
    mov r9d,[r12+CAP]
    test r9d,r9d
    jle .Lreject
    mov r10d,[r12+LEN]
    cmp r10d,r9d
    jae .Lreject
    cmp byte ptr [r11+r10],0
    jne .Lreject

    /* Reject aliases even if the commit starts just before the buffer.
     * An accepted string including its terminator cannot exceed capacity. */
    mov rcx,r13
    sub rcx,r11
    jb .Lprefix
    cmp rcx,r9
    jb .Lreject
    jmp .Lrange
.Lprefix:
    neg rcx
    cmp rcx,r9
    jae .Lrange
    mov rdi,r13
    xor eax,eax
    repne scasb
    jne .Lreject
.Lrange:
    mov eax,[r12+CUR]
    mov edx,[r12+ANC]
    cmp eax,edx
    jbe 1f
    xchg eax,edx
1:  cmp edx,r10d
    ja .Lreject
    boundary rax
    boundary rdx
    /* Unsigned checks reject negative counts and preclude addition overflow. */
    cmp ebx,eax
    ja .Lreject
    sub r10d,edx
    cmp ebp,r10d
    ja .Lreject
    sub eax,ebx
    add edx,ebp
    boundary rax
    boundary rdx

    movups xmm0,[r12]
    movups xmm1,[r12+16]
    movups [rsp+TMP],xmm0
    movups [rsp+TMP+16],xmm1
    mov [rsp+TMP+CUR],eax
    mov [rsp+TMP+ANC],edx
    lea ARG1,[rsp+TMP]
    mov ARG2,r13
    call aui_edit_insert
    test eax,eax
    jz .Ldone
    mov edx,[rsp+TMP+LEN]
    mov rcx,[rsp+TMP+CUR]
    mov [r12+LEN],edx
    mov [r12+CUR],rcx
    jmp .Ldone
.Lreject:
    xor eax,eax
.Ldone:
    end_aui aui_edit_apply_ime
