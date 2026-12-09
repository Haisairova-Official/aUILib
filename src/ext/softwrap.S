.intel_syntax noprefix
#include "../abi.inc"
begin_aui aui_soft_wrap
    mov r12,ARG1
    mov r13d,ARG2D
    mov r14,ARG3
    mov r15,ARG4
    test r15,r15
    jz .Lbad
    mov ebp,[r15+4]
    mov r15d,[r15]
    lea eax,[rbp-1]
    cmp eax,16384
    jae .Lbad
    lea eax,[r15-1]
    cmp eax,16384
    jae .Lbad
    xor eax,eax
    test r13d,r13d
    js .Lbad
    jz .Ldone
    test r12,r12
    jz .Lbad
    mov eax,r13d
    imul eax,ebp
    jo .Lbad
    /* Validate before changing the first cell. */
    mov r8,r12
    xor ecx,ecx
1:  cmp dword ptr [r8+16],16384
    ja .Lbad
    test r14,r14
    jz 2f
    cmp dword ptr [r14+rcx*4],2
    ja .Lbad
2:  add r8,24
    inc ecx
    cmp ecx,r13d
    jb 1b
    xor esi,esi                  /* index of next unplaced cell */
    xor ebx,ebx                  /* lines */
    xor edi,edi                  /* y */
.Lline:
    mov r8,r12
    mov ecx,esi
    mov r10d,esi                 /* last allowed boundary */
    xor r9d,r9d
.Lscan:
    add r9d,[r8+16]
    cmp r9d,r15d
    ja .Loverflow
    add r8,24
    inc ecx
    cmp ecx,r13d
    je .Lplace
    test r14,r14
    jz .Lscan
    mov edx,[r14+rcx*4-4]
    cmp edx,2
    je .Lplace
    test edx,edx
    cmovnz r10d,ecx
    jmp .Lscan
.Loverflow:
    cmp ecx,esi
    jne 1f
    inc ecx                      /* allow one oversize cell */
    jmp .Lplace
1:  cmp r10d,esi
    cmova ecx,r10d
.Lplace:
    xor edx,edx
1:  mov [r12+8],edx
    mov [r12+12],edi
    mov [r12+20],ebp
    add edx,[r12+16]
    add r12,24
    inc esi
    cmp esi,ecx
    jb 1b
    add edi,ebp
    inc ebx
    cmp esi,r13d
    jb .Lline
    mov eax,ebx
    jmp .Ldone
.Lbad:
    mov eax,-1
.Ldone:
    end_aui aui_soft_wrap
