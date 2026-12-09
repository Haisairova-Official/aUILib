.intel_syntax noprefix
#include "../abi.inc"

#if !defined(AUI_SELECT) || defined(AUI_USE_TOUCH)
/* Contacts are 32 bytes each. state=0 free, 1 pending, 2 drag, 3 held.
 * Search the entire table before assigning a free slot to a new contact. */
begin_aui aui_touch
    mov r12, ARG1
    mov r13d, ARG2D
    mov r14, ARG3
    mov r15, ARG4
    test r15, r15
    jz .Linvalid
    test r12, r12
    jz .Linvalid
    test r14, r14
    jz .Linvalid
    lea eax, [r13-1]
    cmp eax, 4095
    ja .Linvalid
    mov edi, [r14]
    lea eax, [rdi-1]
    cmp eax, 4
    ja .Linvalid
    mov esi, [r14+4]
    mov ecx, [r14+8]
    mov edx, [r14+12]
    mov ebp, [r14+16]
    cmp edi, 4
    jae .Lprepare
    mov r11d, [r14+20]
    lea eax, [rcx+0x40000000]
    lea r8d, [rdx+0x40000000]
    or eax, r8d
    or eax, r11d
    js .Linvalid
.Lprepare:
    mov [r15+4], esi
    mov [r15+8], ecx
    mov [r15+12], edx
    mov qword ptr [r15+16], 0
    mov [r15+24], ebp
    mov dword ptr [r15+28], 0
    cmp edi, 5
    je .Lreset
    xor ebx, ebx
.Lscan:
    cmp dword ptr [r12], 0
    cmove rbx, r12
    je 1f
    cmp [r12+4], esi
    je .Lfound
1:  add r12, 32
    dec r13d
    jnz .Lscan
    cmp edi, 1
    jne .Lnone
    test rbx, rbx
    jz .Linvalid
    mov [rbx], edi
    mov [rbx+4], esi
    mov [rbx+8], ecx
    mov [rbx+12], edx
    mov [rbx+16], ecx
    mov [rbx+20], edx
    mov [rbx+24], ebp
    mov [rbx+28], ebp
    jmp .Lemit
.Lfound:
    cmp edi, 1
    je .Lnone
    cmp edi, 4
    je .Lrelease
    mov eax, ebp
    sub eax, [r12+28]
    js .Lnone
    mov [r15+28], eax
    cmp dword ptr [r12], 3
    je .Lheld
    cmp dword ptr [r12], 2
    je .Ldrag
    mov eax, ecx
    sub eax, [r12+8]
    mov r8d, edx
    sub r8d, [r12+12]
    /* Unsigned (delta + slop) <= 2*slop covers both signs. */
    add eax, r11d
    add r8d, r11d
    add r11d, r11d
    cmp eax, r11d
    ja .Ldrag
    cmp r8d, r11d
    ja .Ldrag
    cmp edi, 3
    je .Ltap
    xor edi, edi
    jmp .Lupdate
.Ldrag:
    mov eax, ecx
    sub eax, [r12+16]
    mov [r15+16], eax
    mov eax, edx
    sub eax, [r12+20]
    mov [r15+20], eax
    cmp edi, 3
    je .Lenddrag
    mov dword ptr [r12], 2
    mov edi, 7
.Lupdate:
    mov [r12+16], ecx
    mov [r12+20], edx
    mov [r12+28], ebp
    jmp .Lemit
.Lheld:
    cmp edi, 3
    jne .Lnone
.Lenddrag:
    mov edi, 9
    jmp .Lrelease
.Ltap:
    mov edi, 8
.Lrelease:
    mov dword ptr [r12], 0
    jmp .Lemit
.Lreset:
    mov dword ptr [r12], 0
    add r12, 32
    dec r13d
    jnz .Lreset
    jmp .Lemit
.Linvalid:
    mov eax, -1
    test r15, r15
    jz .Lexit
    mov edi, eax
    jmp .Lemit
.Lnone:
    xor edi, edi
.Lemit:
    mov [r15], edi
    mov eax, edi
.Lexit:
    end_aui aui_touch
#endif

#if !defined(AUI_SELECT) || defined(AUI_USE_GESTURESCROLL)
begin_aui aui_gesture_scroll
    mov r12, ARG1
    mov r13, ARG2
    mov r14d, ARG3D
    xor eax, eax
    test r12, r12
    jz 2f
    test r13, r13
    jz 2f
    cmp dword ptr [r13], 7
    je 1f
    cmp dword ptr [r13], 9
    jne 2f
1:  mov ebx, [r12+8]
    mov eax, [r13+20]
    test r14d, r14d
    cmovne eax, [r13+16]
    neg eax
    mov ARG1, r12
    mov ARG2D, eax
    call aui_scroll_by
    xor eax, eax
    cmp [r12+8], ebx
    setne al
2:  end_aui aui_gesture_scroll
#endif

#if !defined(AUI_SELECT) || defined(AUI_USE_LONGPRESS)
begin_aui aui_long_press
    mov r12, ARG1
    mov r13d, ARG2D
    mov r14, ARG3
    mov r15d, ARG4D
    xor eax, eax
    test r12, r12
    jz 3f
    test r14, r14
    jz 3f
    lea ecx, [r13-1]
    cmp ecx, 4095
    ja 3f
    test r15d, r15d
    js 3f
    cmp dword ptr [r14], 6
    jne 3f
    mov ecx, [r14+4]
1:  cmp dword ptr [r12], 1
    jne 2f
    cmp [r12+4], ecx
    je .Ltimer
2:  add r12, 32
    dec r13d
    jnz 1b
    jmp 3f
.Ltimer:
    mov edx, [r14+16]
    mov ecx, edx
    sub ecx, [r12+28]
    js 3f
    mov ecx, edx
    sub ecx, [r12+24]
    cmp ecx, r15d
    jb 3f
    mov [r12+28], edx
    mov dword ptr [r12], 3
    mov eax, 10
3:  end_aui aui_long_press
#endif

#if !defined(AUI_SELECT) || defined(AUI_USE_INERTIA)
/* speed in px/s. carry retains signed fractions in 1/2000-pixel units.
 * Integrate a linear 4000 px/s^2 deceleration, clipping the final interval. */
begin_aui aui_inertia
    mov r12, ARG1
    mov r13, ARG2
    mov r14d, ARG3D
    mov r15d, ARG4D
    test r12, r12
    jz .Lzero
    test r13, r13
    jz .Ltick
    mov ebx, [r13]
    mov esi, [r13+4]
    cmp ebx, 5
    je .Lstop
    cmp ebx, 1
    je .Lstart
    cmp esi, [r12+4]
    jne .Lzero
    cmp ebx, 4
    je .Lstop
    cmp dword ptr [r12], 1
    jne .Lzero
    cmp ebx, 8
    je .Lstop
    cmp ebx, 7
    je .Lsample
    cmp ebx, 9
    jne .Lzero
.Lsample:
    mov ecx, [r13+28]
    xor eax, eax
    cmp ecx, 100
    ja .Lsave
    mov edx, [r13+20]
    test r15d, r15d
    cmovne edx, [r13+16]
    test edx, edx
    jnz .Lspeed
    cmp ebx, 9
    cmove eax, [r12+8]
    jmp .Lsave
.Lspeed:
    test ecx, ecx
    jnz 1f
    inc ecx
1:  movsxd rax, edx
    imul rax, rax, -1000
    cqo
    idiv rcx
    mov rdx, -8192
    cmp rax, rdx
    cmovl rax, rdx
    mov edx, 8192
    cmp rax, rdx
    cmovg rax, rdx
.Lsave:
    mov [r12+8], eax
    cmp ebx, 9
    jne .Lzero
    test eax, eax
    jz .Lstop
    mov dword ptr [r12], 2
    mov ecx, [r13+24]
    mov [r12+16], ecx
    jmp .Lzero
.Lstart:
    mov [r12], ebx
    mov [r12+4], esi
    mov qword ptr [r12+8], 0
    mov dword ptr [r12+16], 0
    jmp .Lzero
.Ltick:
    cmp dword ptr [r12], 2
    jne .Lzero
    mov ecx, r14d
    sub ecx, [r12+16]
    test ecx, ecx
    jle .Lzero
    cmp ecx, 250
    ja .Lstop
    mov [r12+16], r14d
    mov esi, [r12+8]
    mov edx, esi
    neg edx
    cmovs edx, esi
    lea eax, [rcx*4]
    cmp edx, eax
    ja .Lcoast
    lea ecx, [rdx+3]
    shr ecx, 2
    xor edx, edx
    mov [r12], edx
    jmp .Ldistance
.Lcoast:
    sub edx, eax
    mov eax, edx
    neg eax
    test esi, esi
    cmovs edx, eax
.Ldistance:
    mov [r12+8], edx
    lea eax, [rsi+rdx]
    imul eax, ecx
    add eax, [r12+12]
    cdq
    mov ecx, 2000
    idiv ecx
    mov [r12+12], edx
    jmp .Lready
.Lstop:
    mov qword ptr [r12], 0
    mov qword ptr [r12+8], 0
    mov dword ptr [r12+16], 0
.Lzero:
    xor eax, eax
.Lready:
    end_aui aui_inertia
#endif
