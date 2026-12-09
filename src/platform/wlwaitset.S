/* One poll per batch. Nine pollfds per source: display/host then the
 * optional eight transfer and repeat slots. No allocation or fd ownership.
 * The caller drains marked windows, so waiting never borrows a payload. */
.intel_syntax noprefix
#include "../abi.inc"
#include "wlstate.inc"

.section .text.aui_wait_now,"ax",@progbits
.globl aui_wait_now
.type aui_wait_now,@function
aui_wait_now:
#ifdef AUI_HAS_WAIT
    jmp aui_now_ms
#else
    sub rsp,24
    mov edi,1
    mov rsi,rsp
    call clock_gettime@PLT
    imul rcx,[rsp],1000
    mov rax,[rsp+8]
    xor edx,edx
    mov esi,1000000
    div rsi
    add rax,rcx
    add rsp,24
    ret
#endif
.size aui_wait_now,.-aui_wait_now

begin_aui aui_wait
    sub rsp,1152
    test rdi,rdi
    jz .Lerr
    lea eax,[rsi-1]
    cmp eax,15
    ja .Lerr
    mov r12,rdi
    mov r13d,esi
    shl r13,5
    add r13,r12
    movsxd r14,edx
    test edx,edx
    js 1f
    call aui_wait_now
    add r14,rax
    jmp .Lretry
1:  mov r14,-1
.Lretry:
    mov r15,r14
    mov rbx,r12
.Lpending:
    mov dword ptr [rbx+24],0
    mov rdi,[rbx]
    test rdi,rdi
    jz 1f
    mov rdi,[rdi+DISPLAY]
    call wl_display_dispatch_pending@PLT
    test eax,eax
    js .Lerr
1:  add rbx,32
    cmp rbx,r13
    jb .Lpending
    mov rdi,rsp
    mov esi,-1
    mov edx,1152
    call memset@PLT
    mov rbx,r12
    mov rbp,rsp
.Lsource:
    mov rax,[rbx+8]
    test rax,rax
    jz 1f
    cmp rax,r15
    cmovb r15,rax
1:  mov rdi,[rbx]
    test rdi,rdi
    jnz .Lwindow
    mov eax,[rbx+16]
    cmp eax,-1
    jl .Lerr
    mov [rbp],eax
    mov eax,[rbx+20]
    test eax,-6
    jnz .Lerr
    mov [rbp+4],eax
    jmp .Lnext
.Lwindow:
    mov rdi,[rdi+DISPLAY]
    call wl_display_get_fd@PLT
    test eax,eax
    js .Lerr
    mov [rbp],eax
    mov dword ptr [rbp+4],1
    mov rdi,[rbx]
    mov rdi,[rdi+DISPLAY]
    call wl_display_flush@PLT
    test eax,eax
    jns 1f
    call __errno_location@PLT
    cmp dword ptr [rax],11
    jne .Lerr
    mov word ptr [rbp+4],5
1:  mov rdi,[rbx]
    mov eax,[rdi+HEAD]
    cmp eax,[rdi+TAIL]
    jne 2f
    cmp dword ptr [rdi+CLOSED],0
    je 3f
2:  mov dword ptr [rbx+24],131072
    xor r15d,r15d
3:
#ifdef AUI_HAS_WAIT
    add rdi,WAIT_BASE
    xor ecx,ecx
.Lslot:
    cmp qword ptr [rdi],0
    je 4f
    mov rax,[rdi+24]
    mov [rbp+rcx*8+8],rax
    mov rax,[rdi+16]
    test rax,rax
    jz 4f
    cmp rax,r15
    cmovb r15,rax
4:  add rdi,32
    inc ecx
    cmp ecx,WAIT_N
    jb .Lslot
#endif
.Lnext:
    add rbp,72
    add rbx,32
    cmp rbx,r13
    jb .Lsource
    call aui_wait_now
    mov edx,-1
    cmp r15,-1
    je 1f
    xor edx,edx
    sub r15,rax
    jbe 1f
    mov edx,0x7fffffff
    cmp r15,rdx
    cmovb edx,r15d
1:  mov rsi,rbp
    sub rsi,rsp
    shr rsi,3
    mov rdi,rsp
    call poll@PLT
    test eax,eax
    jns .Lready
    call __errno_location@PLT
    cmp dword ptr [rax],4
    jne .Lerr
    jmp .Lretry
.Lready:
    call aui_wait_now
    mov r15,rax
    mov rbx,r12
    mov rbp,rsp
    xor eax,eax
.Lcollect:
    mov edx,[rbx+24]
    mov rdi,[rbx]
    test rdi,rdi
    jnz .Lcheck
    movzx edx,word ptr [rbp+6]
    jmp .Ltimer
.Lcheck:
    cmp word ptr [rbp+6],0
    jne .Lmark
#ifdef AUI_HAS_WAIT
    add rdi,WAIT_BASE
    xor ecx,ecx
.Lcheckslot:
    cmp word ptr [rbp+rcx*8+14],0
    jne .Lmark
    cmp qword ptr [rdi],0
    je 1f
    mov rsi,[rdi+16]
    test rsi,rsi
    jz 1f
    cmp rsi,r15
    jbe .Lmark
1:  add rdi,32
    inc ecx
    cmp ecx,WAIT_N
    jb .Lcheckslot
#endif
    jmp .Ltimer
.Lmark:
    or edx,131072
.Ltimer:
    mov rsi,[rbx+8]
    test rsi,rsi
    jz 1f
    cmp rsi,r15
    ja 1f
    or edx,65536
1:  mov [rbx+24],edx
    cmp edx,1
    sbb eax,-1
    add rbx,32
    add rbp,72
    cmp rbx,r13
    jb .Lcollect
    test eax,eax
    jnz .Lend
    cmp r15,r14
    jb .Lretry
    jmp .Lend
.Lerr:
    mov eax,-1
.Lend:
    add rsp,1152
    end_aui aui_wait
