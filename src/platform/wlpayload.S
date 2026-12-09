/* Owned packet: uint64_t length, then length bytes. No callback-owned
 * addresses escape into the public ring. The last result lives until poll. */
.intel_syntax noprefix
#include "../abi.inc"
#include "wlstate.inc"
.text
.hidden aui_queue_event
/* (window, kind, malloc_packet) -> event; consumes packet even on overflow */
internal aui_packet_push
    push rbx
    push r12
    push r13
    mov r12,rdi
    mov r13,rdx
    mov ebx,[rdi+TAIL]
    call aui_queue_event
    cmp dword ptr [rax],10
    je 1f
    mov [r12+PAYLOADS+rbx*8],r13
    jmp 2f
1:  mov rbx,rax
    mov rdi,r13
    call free@PLT
    mov rax,rbx
2:  pop r13
    pop r12
    pop rbx
    ret

internal aui_packets_clear
    push rbx
    push r12
    sub rsp,8
    mov r12,rdi
    mov ebx,128
1:  dec ebx
    xor edi,edi
    xchg rdi,[r12+PAYLOADS+rbx*8]
    test rdi,rdi
    jz 2f
    call free@PLT
2:  test ebx,ebx
    jnz 1b
    add rsp,8
    pop r12
    pop rbx
    ret

.globl aui_window_payload
.type aui_window_payload,@function
aui_window_payload:
    xor eax,eax
    xor edx,edx
    test rdi,rdi
    jz 1f
    mov rax,[rdi+CURRENT_PACKET]
    test rax,rax
    jz 1f
    mov edx,[rax]
    add rax,8
1:  test rsi,rsi
    jz 2f
    mov [rsi],edx
2:  ret
.size aui_window_payload,.-aui_window_payload

/* Validate a NUL-terminated UTF-8 message. Reject overlong encodings,
 * surrogates and code points above U+10FFFF. Return byte length or -1. */
internal aui_utf8_length
    xor eax,eax
.Lbyte:
    movzx ecx,byte ptr [rdi+rax]
    test ecx,ecx
    jz .Lvalid
    inc eax
    js .Linvalid
    cmp ecx,128
    jb .Lbyte
    cmp ecx,194
    jb .Linvalid
    cmp ecx,244
    ja .Linvalid
    movzx edx,byte ptr [rdi+rax]
    mov esi,1
    cmp ecx,224
    jb .Lcontinuation
    jne 1f
    cmp edx,160
    jb .Linvalid
1:  cmp ecx,237
    jne 2f
    cmp edx,160
    jae .Linvalid
2:  inc esi
    cmp ecx,240
    jb .Lcontinuation
    jne 3f
    cmp edx,144
    jb .Linvalid
3:  inc esi
    cmp ecx,244
    jne .Lcontinuation
    cmp edx,144
    jae .Linvalid
.Lcontinuation:
    movzx edx,byte ptr [rdi+rax]
    sub edx,128
    cmp edx,63
    ja .Linvalid
    inc eax
    js .Linvalid
    dec esi
    jnz .Lcontinuation
    jmp .Lbyte
.Linvalid:
    mov eax,-1
.Lvalid:
    ret
