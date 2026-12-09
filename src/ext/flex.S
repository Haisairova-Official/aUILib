/* Validate the complete layout before publishing any rectangles. Repeating
 * the same greedy line scan needs no heap, scratch buffer or per-line array. */
.intel_syntax noprefix
#include "../abi.inc"
begin_aui aui_flex
    mov r12, ARG1
    mov r13, ARG2
    mov eax, ARG3D
    test r12, r12
    jz .Lbad
    test r13, r13
    jz .Lbad
    dec eax
    cmp eax, 16383
    ja .Lbad
    inc eax
    imul eax, eax, 48
    lea r14, [r13+rax]
    mov eax, [r12+24]
    cmp eax, 1
    ja .Lbad
    cmp dword ptr [r12+28], 1
    ja .Lbad
    mov ecx, eax
    xor ecx, 1
    mov edx, [r12+rax*4]
    mov [rsp+12], edx
    add edx, 16384
    cmp edx, 32768
    ja .Lbad
    mov edx, [r12+rcx*4]
    mov [rsp+16], edx
    add edx, 16384
    cmp edx, 32768
    ja .Lbad
    mov edx, [r12+rax*4+8]
    mov [rsp+4], edx
    mov edx, [r12+rcx*4+8]
    mov [rsp+8], edx
    mov eax, 8
1:  cmp dword ptr [r12+rax], 16384
    ja .Lbad
    add eax, 4
    cmp eax, 24
    jb 1b
    mov rsi, r13
.Lvalidate:
    mov eax, [rsi]
    cmp eax, [rsi+4]
    ja .Lbad
    mov eax, 4
1:  cmp dword ptr [rsi+rax], 16384
    ja .Lbad
    add eax, 4
    cmp eax, 32
    jb 1b
    add rsi, 48
    cmp rsi, r14
    jb .Lvalidate

    mov dword ptr [rsp], 0
.Lpass:
    mov qword ptr [rsp+20], 0       /* cross cursor, line count */
    mov r15, r13
.Lline:
    mov rsi, r15
    xor r8d, r8d                     /* sum of minimum outer sizes */
    xor r9d, r9d                     /* sum of natural outer sizes */
    xor r10d, r10d                   /* sum of grow weights */
    xor r11d, r11d                   /* largest outer cross size */
.Lscan:
    mov edx, [rsi+16]
    add edx, [rsi+20]
    cmp rsi, r15
    je 1f
    add edx, [r12+16]
    cmp dword ptr [r12+28], 0
    je 1f
    lea eax, [rdx+r9]
    add eax, [rsi+4]
    cmp eax, [rsp+4]
    ja .Lendline
1:  add r8d, edx
    add r8d, [rsi]
    add r9d, edx
    add r9d, [rsi+4]
    add r10d, [rsi+8]
    mov eax, [rsi+12]
    add eax, [rsi+24]
    add eax, [rsi+28]
    cmp r11d, eax
    cmovb r11d, eax
    add rsi, 48
    cmp rsi, r14
    jb .Lscan
.Lendline:
    mov eax, [rsp+20]
    add r11d, eax
    cmp r11d, [rsp+8]
    ja .Lbad
    add r11d, [r12+20]
    mov [rsp+20], r11d
    add eax, [rsp+16]
    mov [rsp+28], eax
    inc dword ptr [rsp+24]
    mov eax, [rsp+4]
    cmp eax, r8d
    jb .Lbad
    cmp dword ptr [rsp], 0
    je .Ladvance

    /* Shrink line: base=minimum, weight=natural-minimum.
     * Grow line: base=natural, weight=grow. Rounding remainder is always
     * carried to the next item, so the last positive weight absorbs it. */
    cmp eax, r9d
    jb 1f
    sub eax, r9d
    mov r9d, r10d
    mov r10d, 4
    jmp 2f
1:  sub eax, r8d
    sub r9d, r8d
    xor r10d, r10d
2:  mov r8d, eax
    mov r11d, [rsp+12]
.Lplace:
    add r11d, [r15+16]
    mov ebx, [r15+r10]
    mov ebp, [r15+8]
    test r10d, r10d
    jnz 1f
    mov ebp, [r15+4]
    sub ebp, ebx
1:  test ebp, ebp
    jz 2f
    mov eax, r8d
    imul eax, ebp
    xor edx, edx
    div r9d
    sub r8d, eax
    sub r9d, ebp
    add ebx, eax
2:  mov eax, [rsp+28]
    add eax, [r15+24]
    mov edx, [r15+12]
    cmp dword ptr [r12+24], 0
    jne .Lcolumn
    mov [r15+32], r11d
    mov [r15+36], eax
    mov [r15+40], ebx
    mov [r15+44], edx
    jmp 3f
.Lcolumn:
    mov [r15+32], eax
    mov [r15+36], r11d
    mov [r15+40], edx
    mov [r15+44], ebx
3:  add r11d, ebx
    add r11d, [r15+20]
    add r11d, [r12+16]
    add r15, 48
    cmp r15, rsi
    jb .Lplace
.Ladvance:
    mov r15, rsi
    cmp r15, r14
    jb .Lline
    inc dword ptr [rsp]
    cmp dword ptr [rsp], 2
    jb .Lpass
    mov eax, [rsp+24]
    jmp .Ldone
.Lbad:
    xor eax, eax
.Ldone:
    end_aui aui_flex
