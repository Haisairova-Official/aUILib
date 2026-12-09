.intel_syntax noprefix
#include "abi.inc"
/* Fixed-height virtual list: no allocation or work proportional to row count.
 * The host renders at most page rows; follow only while already at the end. */
begin_aui aui_viewport
    mov r12,ARG1
    mov ebx,ARG2D
    mov ebp,ARG3D
    mov r14d,ARG4D
    xor eax,eax
    test ebp,ebp
    jle .Ldone
    test r14d,r14d
    jle .Ldone
    mov r15d,[r12]
    sub r15d,[r12+4]
    sub r15d,[r12+8]
    mov eax,ebp
    xor edx,edx
    div r14d
    test eax,eax
    jnz 1f
    inc eax
1:  mov ARG1,r12
    mov ARG2D,ebx
    mov ARG3D,eax
    call aui_scroll_range
    test r15d,r15d
    jg 2f
    mov ARG1,r12
    mov ARG2D,0x7fffffff
    call aui_scroll_by
2:  mov eax,[r12]
    sub eax,[r12+8]
    cmp eax,[r12+4]
    cmovg eax,[r12+4]
.Ldone:
    end_aui aui_viewport
