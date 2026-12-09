.intel_syntax noprefix
#include "../abi.inc"
/* Each pending box is [left, top, right, bottom]. The empty identity for
 * min/max union is [width, height, 0, 0]. Clip before touching either box. */
.macro clip offset, bound, lo, hi, wide
    movsxd \wide, dword ptr [r8+\offset+8]
    test \hi,\hi
    jle .Ltake
    movsxd rax, dword ptr [r8+\offset]
    add \wide,rax
    jle .Ltake
    cmp eax,\bound
    jge .Ltake
    xor \lo,\lo
    test eax,eax
    cmovg \lo,eax
    cmp \hi,\bound
    cmova \hi,\bound
.endm
.macro accumulate offset, edge, skip
    cmp [rdi+\offset],\edge
    \skip 1f
    mov [rdi+\offset],\edge
1:
.endm
begin_aui aui_damage
    mov r12,ARG1
    mov r13d,ARG2D
    mov ebx,ARG3D
    mov ebp,ARG4D
#ifdef _WIN32
    mov r8,[rsp+208]
    mov r9,[rsp+216]
#endif
    test r12,r12
    jz .Lbad
    test r9,r9
    jz .Lbad
    cmp r13d,1
    ja .Lbad
    lea eax,[rbx-1]
    cmp eax,16384
    jae .Lbad
    lea eax,[rbp-1]
    cmp eax,16384
    jae .Lbad
    lea rdi,[r12+8]
    shl r13d,4
    add r13,rdi
    test r8,r8
    jz .Lfull
    cmp [r12],ebx
    jne .Lfull
    cmp [r12+4],ebp
    jne .Lfull
    /* Endpoints in 1..2*INT_MAX fit an unsigned word after the signed test. */
    clip 0, ebx, ecx, r10d, r10
    clip 4, ebp, edx, r11d, r11
    mov eax,2
.Lmerge:
    accumulate 0, ecx, jle
    accumulate 4, edx, jle
    accumulate 8, r10d, jge
    accumulate 12, r11d, jge
    add rdi,16
    dec eax
    jnz .Lmerge
    jmp .Ltake
.Lfull:
    mov [r12],ebx
    mov [r12+4],ebp
    movq xmm0,[r12]
    pslldq xmm0,8
    movdqu [rdi],xmm0
    movdqu [rdi+16],xmm0
.Ltake:
    movdqu xmm0,[r13]
    movq xmm1,[r12]
    movdqu [r13],xmm1
    xor eax,eax
    movdqa xmm1,xmm0
    pslldq xmm1,8
    psubd xmm0,xmm1
    pextrw edx,xmm0,4
    test dx,dx
    jle 1f
    inc eax
    jmp 2f
1:  pxor xmm0,xmm0
2:  movdqu [r9],xmm0
    jmp .Ldone
.Lbad:
    mov eax,-1
.Ldone:
    end_aui aui_damage
