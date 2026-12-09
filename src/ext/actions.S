.intel_syntax noprefix
#include "../abi.inc"

#if !defined(AUI_SELECT) || defined(AUI_USE_ACTIONS)
begin_aui aui_action_match
    mov r12, ARG1
    mov r13, ARG2
    mov r14d, ARG3D
    xor eax, eax
    test r12, r12
    jz .Lmatch_done
    mov dword ptr [r12+20], 0
    mov ecx, [r12+8]
    cmp ecx, 2
    jne 1f
    mov dword ptr [r12+16], 0
    cmp dword ptr [r12], 1
    jne .Lmatch_done
    jmp 2f
1:  cmp ecx, 1
    jne .Lmatch_done
2:  mov edx, [r12]
    dec edx
    cmp edx, 2
    ja .Lmatch_done
    test r13, r13
    jz .Lmatch_done
    test r14d, r14d
    jle .Lmatch_done
    mov r10, [r12]                  /* source + code */
    mov r11d, [r12+12]
.Lmatch:
    cmp [r13], r10
    jne .Lnext
    cmp [r13+8], r11d
    jne .Lnext
    test byte ptr [r13+16], 2
    jnz .Lmatch_done
    cmp ecx, 2
    jne 3f
    test byte ptr [r13+16], 1
    jz .Lmatch_done
3:  cmp dword ptr [r13+12], 0
    jle .Lmatch_done
    mov eax, [r13+12]
    mov [r12+20], eax
    jmp .Lmatch_done
.Lnext:
    add r13, 20
    dec r14d
    jnz .Lmatch
.Lmatch_done:
    end_aui aui_action_match
#endif

#if !defined(AUI_SELECT) || defined(AUI_USE_FOCUSROUTE)
/* The existing dispatcher owns Tab order. When a scope is active, keep
 * stepping until the next focusable node belongs to it, or the first
 * candidate repeats. No temporary node array or caller mutation. */
begin_aui aui_focus_route
    mov r12, ARG1
    mov r13, ARG2
    mov r14d, ARG3D
    mov r15, ARG4
    xor eax, eax
    test r12, r12
    jz .Ldone
    test r13, r13
    jz .Lclear
    test r14d, r14d
    jle .Lclear
    test r15, r15
    jz .Lclear
    mov ebx, [r15+24]
    cmp ebx, r14d
    ja .Lclear
    cmp dword ptr [r15], 6
    je .Lclear
    cmp dword ptr [r15], 5
    jne 1f
    mov qword ptr [r12], 0
    jmp .Lfocus
1:  mov eax, [r12]
    call .Lvalid
    mov [r12], eax
    mov eax, [r12+4]
    call .Lvalid
    mov [r12+4], eax
.Lfocus:
    mov eax, [r12+8]
    cmp dword ptr [r15], 4
    cmove eax, [r15+4]
    call .Lvalid
    test eax, eax
    jz 2f
    imul r10, rax, 40
    test byte ptr [r13+r10-20], 4
    jnz 2f
    xor eax, eax
2:  mov [r12+8], eax
    cmp dword ptr [r15], 1
    jne .Ldone
    cmp dword ptr [r15+8], 1
    jne .Ldone
    cmp dword ptr [r15+20], 0
    jne .Ldone
    cmp dword ptr [r15+12], 1
    ja .Ldone
    mov ecx, [r15+4]
    cmp ecx, -9
    je .Ltab
    cmp ecx, 9
    jne .Ldone
    cmp dword ptr [r15+12], 0
    je .Ltab
    neg ecx
.Ltab:
    mov qword ptr [rsp+32], 5
    mov dword ptr [rsp+40], 0
    mov [rsp+44], ecx
    mov qword ptr [rsp+48], 0
    xor ebp, ebp
.Lstep:
    mov ARG1, r12
    mov ARG2, r13
    mov ARG3D, r14d
    lea ARG4, [rsp+32]
    call aui_dispatch
    mov eax, [r12+8]
    cmp eax, ebp
    je .Lempty
    test ebp, ebp
    cmovz ebp, eax
    call .Lvalid
    test eax, eax
    jz .Lstep
    jmp .Ldone
.Lclear:
    mov qword ptr [r12], 0
.Lempty:
    xor eax, eax
    mov [r12+8], eax
.Ldone:
    end_aui aui_focus_route

/* eax -> valid ID or 0. Both the subtree root and all its parents
 * must be visible and enabled. Strictly decreasing parent IDs terminate. */
.Lvalid:
    lea edx, [rax-1]
    cmp edx, r14d
    jae .Linvalid
    mov edx, eax
    mov r11d, ebx
.Lancestor:
    cmp edx, ebx
    jne 1f
    xor r11d, r11d
1:  imul r10, rdx, 40
    test byte ptr [r13+r10-20], 3
    jnz .Linvalid
    mov ecx, [r13+r10-24]
    cmp ecx, edx
    jae .Linvalid
    mov edx, ecx
    test edx, edx
    jnz .Lancestor
    test r11d, r11d
    jnz .Linvalid
    ret
.Linvalid:
    xor eax, eax
    ret
#endif
