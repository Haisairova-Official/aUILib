/* Optional Linux eventfd. This adapter owns no window or display. */
.intel_syntax noprefix
#include "../abi.inc"
.macro wake_begin name
    .section .text.\name,"ax",@progbits
    .globl \name
    .type \name,@function
\name:
.endm
wake_begin aui_wake_open
    xor edi,edi
    mov esi,0x80800             /* EFD_CLOEXEC | EFD_NONBLOCK */
    jmp eventfd@PLT
.size aui_wake_open,.-aui_wake_open

/* Keep the same descriptor across EINTR, independent of caller-saved
 * registers. A read drains the entire count, including coalesced signals. */
.macro wake_io name,send
    wake_begin \name
    sub rsp,24
    mov [rsp+8],edi
1:  mov edi,[rsp+8]
.if \send
    mov esi,1
    call eventfd_write@PLT
.else
    mov rsi,rsp
    call eventfd_read@PLT
.endif
    test eax,eax
    jz 2f
    call __errno_location@PLT
    mov eax,[rax]
    cmp eax,4                   /* EINTR */
    je 1b
    cmp eax,11                  /* EAGAIN */
    setne al
    movzx eax,al
    neg eax
    jmp 3f
2:  inc eax
3:  add rsp,24
    ret
    .size \name,.-\name
.endm
wake_io aui_wake_signal,1
wake_io aui_wake_take,0

wake_begin aui_wake_close
    /* Never retry close on Linux. Another thread may already own that fd. */
    jmp close@PLT
.size aui_wake_close,.-aui_wake_close
