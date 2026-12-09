.intel_syntax noprefix
#include "abi.inc"
/* The event path walks the caller's array, with no heap or recursion.
 * r12=state, r13=nodes, r14d=count, r15=message, ebx=current ID. */
begin_aui aui_dispatch
    mov r12,ARG1
    mov r13,ARG2
    mov r14d,ARG3D
    mov r15,ARG4
    test r14d,r14d
    jle .Lclear
    mov ebp,[r15]
    cmp ebp,7
    je .Lclear
    cmp ebp,5
    jae .Lkeyboard
    mov ebx,r14d
.Lscan:
    mov edx,1
    call .Lvalid
    jnz .Lhit
    dec ebx
    jnz .Lscan
.Lhit:
    mov [r12],ebx
    cmp ebp,2
    jne .Lcaptured
    mov [r12+4],ebx
    mov dword ptr [r12+8],0
    mov eax,ebx
.Lnearest:
    test eax,eax
    jz .Ldeliver
    imul r10,rax,40
    test dword ptr [r13+r10-20],4
    jnz .Lfocus
    mov eax,[r13+r10-24]
    jmp .Lnearest
.Lfocus:
    mov [r12+8],eax
    jmp .Ldeliver
.Lcaptured:
    cmp ebp,4
    je .Ldeliver
    cmp dword ptr [r12+4],0
    je .Ldeliver
    mov ebx,[r12+4]
    cmp ebp,3
    jne 1f
    mov dword ptr [r12+4],0
1:  xor edx,edx
    call .Lvalid
    jnz .Ldeliver
    mov dword ptr [r12+4],0
    jmp .Lnone
.Lkeyboard:
    mov ebx,[r12+8]
    cmp ebp,5
    jne .Lkeytarget
    mov eax,[r15+12]
    mov ebp,1
    cmp eax,9
    je .Ltab
    cmp eax,-9
    jne .Lkeytarget
    neg ebp
.Ltab:
    mov esi,r14d
.Lseek:
    add ebx,ebp
    test ebx,ebx
    cmovle ebx,r14d
    cmp ebx,r14d
    jbe 1f
    mov ebx,1
1:  xor edx,edx
    call .Lvalid
    jz 2f
    imul r10,rbx,40
    test dword ptr [r13+r10-20],4
    jnz .Ltabfound
2:  dec esi
    jnz .Lseek
    xor ebx,ebx
.Ltabfound:
    mov [r12+8],ebx
    jmp .Lnone
.Lkeytarget:
    xor edx,edx
    call .Lvalid
    jnz .Ldeliver
    mov dword ptr [r12+8],0
    jmp .Lnone
.Ldeliver:
    test ebx,ebx
    jz .Lnone
    imul r10,rbx,40
    lea rbp,[r13+r10-40]
    mov r11,[rbp+24]
    test r11,r11
    jz .Lparent
    mov ARG1,[rbp+32]
    mov ARG2D,ebx
    mov ARG3,r15
    call r11
    test eax,eax
    jnz .Lconsumed
.Lparent:
    mov eax,[rbp+16]
    cmp eax,ebx
    jae .Lnone
    mov ebx,eax
    jmp .Ldeliver
.Lclear:
    mov qword ptr [r12],0
    mov dword ptr [r12+8],0
.Lnone:
    xor eax,eax
    jmp .Ldone
.Lconsumed:
    mov eax,ebx
.Ldone:
    end_aui aui_dispatch

/* Leaf: ZF clear iff this node and all ancestors are enabled, visible
 * and (when edx != 0) contain the pointer. Reject cyclic parent chains. */
.Lvalid:
    lea eax,[rbx-1]
    cmp eax,r14d
    jae .Linvalid
    mov eax,ebx
.Lancestor:
    imul r10,rax,40
    lea r10,[r13+r10-40]
    test dword ptr [r10+20],3
    jnz .Linvalid
    test edx,edx
    jz .Lascend
    cmp eax,ebx
    jne 1f
    test dword ptr [r10+20],8
    jnz .Linvalid
1:  mov ecx,[r15+4]
    sub ecx,[r10]
    cmp ecx,[r10+8]
    jae .Linvalid
    mov ecx,[r15+8]
    sub ecx,[r10+4]
    cmp ecx,[r10+12]
    jae .Linvalid
.Lascend:
    mov ecx,[r10+16]
    cmp ecx,eax
    jae .Linvalid
    mov eax,ecx
    test eax,eax
    jnz .Lancestor
    or eax,1
    ret
.Linvalid:
    xor eax,eax
    ret
