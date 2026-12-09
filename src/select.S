.intel_syntax noprefix
#include "abi.inc"
/* One state machine shared by popup menus, combo boxes and tab strips.
 * Negative commands navigate; nonnegative values address an item directly. */
begin_aui aui_select
    mov r12,ARG1
    mov r13,ARG2
    mov ebx,ARG3D
    mov ebp,[r12+4]
    xor eax,eax
    test r13,r13
    jz .Lcancel
    cmp ebx,-1
    je .Lopen
    cmp ebx,-2
    je .Lnext
    cmp ebx,-3
    je .Lnext
    cmp ebx,-4
    je .Lcommit
    cmp ebx,-5
    je .Lcancel
    cmp ebx,63
    ja .Ldone
    mov ebp,ebx
.Lcommit:
    cmp ebp,63
    ja .Ldone
    bt r13,rbp
    jnc .Ldone
    mov [r12+4],ebp
    mov dword ptr [r12+8],0
    cmp [r12],ebp
    je .Ldone
    mov [r12],ebp
    inc eax
    jmp .Ldone
.Lopen:
    mov ebp,[r12]
    cmp ebp,63
    ja 1f
    bt r13,rbp
    jc .Lhighlight
1:  mov ebp,-1
.Lnext:
    mov ARG1,r13
    mov ARG2D,ebp
    xor ARG3D,ARG3D
    cmp ebx,-3
    sete al
    movzx ARG3D,al
    call aui_focus_next
    mov ebp,eax
.Lhighlight:
    mov [r12+4],ebp
    mov dword ptr [r12+8],1
    xor eax,eax
    jmp .Ldone
.Lcancel:
    mov ebp,[r12]
    mov [r12+4],ebp
    mov dword ptr [r12+8],0
.Ldone:
    end_aui aui_select
