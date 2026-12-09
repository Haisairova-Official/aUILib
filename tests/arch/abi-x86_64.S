/* SysV AMD64: six integer argument registers, four extra stack slots.
 * No floating-point registers are callee-saved on this ABI. */
.intel_syntax noprefix
.text
.globl abi_probe
.type abi_probe, @function
abi_probe:
    push rbp
    push rbx
    push r12
    push r13
    push r14
    push r15
    sub rsp, 56
    mov [rsp+32], rsi
    mov [rsp+40], rsp
    mov r11, rdi
    mov r10, rsi
    mov rbp, -6
    mov rbx, -3
    mov r12, -12
    mov r13, -13
    mov r14, -14
    mov r15, -15
    mov rdi, [r10]
    mov rsi, [r10+8]
    mov rdx, [r10+16]
    mov rcx, [r10+24]
    mov r8, [r10+32]
    mov r9, [r10+40]
    movdqu xmm0, [r10+48]
    movdqu xmm1, [r10+64]
    movdqu [rsp], xmm0
    movdqu [rsp+16], xmm1
    call r11
    mov r10, [rsp+32]
    mov [r10+80], rax
    mov eax, 1
    cmp [rsp+40], rsp
    jne .Ldone
    cmp rbp, -6
    jne .Ldone
    cmp rbx, -3
    jne .Ldone
    .irp n,12,13,14,15
        cmp r\n, -\n
        jne .Ldone
    .endr
    xor eax, eax
.Ldone:
    add rsp, 56
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    pop rbp
    ret
.size abi_probe, .-abi_probe

.globl abi_bad
.type abi_bad, @function
abi_bad:
    xor r12d, r12d
    ret
.size abi_bad, .-abi_bad

.macro check_entry name
    .globl \name
    .type \name, @function
\name:
    lea rax, [rsp+8]
    test eax, 15
    jnz 1f
    jmp \name\()_body
1:  xor eax, eax
    ret
    .size \name, .-\name
.endm
check_entry abi_ten
check_entry abi_callback
.section .note.GNU-stack,"",@progbits
