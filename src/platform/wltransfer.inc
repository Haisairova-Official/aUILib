/* Wayland transfer slots 1..7. Slot zero belongs to keyboard repeat.
 * Packet storage: length:u32, then either offset:u32 for a sender or
 * capacity_in_pages:u16, kind:u16 for a reader. After successful EOF the
 * latter fields are cleared, yielding the public { uint64 length; bytes[] }.
 * At most one nonblocking read/write per ready slot per dispatch. */
.text
.equ IO_MAX,1048576
.hidden aui_now_ms
.hidden aui_utf8_length
internal aui_io_send
    xor r8d,r8d
    jmp .LtxQueue
internal aui_io_read
    mov r8d,edx
    xor edx,edx
    mov ecx,4097                  /* 4096 bytes + one byte lookahead */
    test r8d,r8d
    jnz .LtxQueue
    mov ecx,-1
fn .LtxQueue
    mov r13d,esi
    mov r14,rdx
    mov r15d,ecx
    mov ebp,r8d
    mov ebx,-1
    test r12,r12
    jz .LtxReject
    test r13d,r13d
    js .LtxReject
    test r15d,r15d
    js .LtxReject
    test ebp,ebp
    jz 1f
    cmp ebp,13
    je 2f
    cmp ebp,17
    jne .LtxReject
    jmp 2f
1:  test r15d,r15d
    jz 2f
    test r14,r14
    jz .LtxReject
    mov ebx,-3
    cmp r15d,IO_MAX
    ja .LtxReject
2:  lea rax,[r12+WAIT_BASE+32]
    lea rdx,[r12+WAIT_BASE+32*WAIT_N]
3:  cmp qword ptr [rax],0
    je 4f
    add rax,32
    cmp rax,rdx
    jb 3b
    mov ebx,-5
    jmp .LtxReject
4:  mov [rsp+56],rax
    mov ebx,-2
    mov edi,r13d
    mov esi,3                     /* F_GETFL */
    xor eax,eax
    call fcntl@PLT
    test eax,eax
    js .LtxReject
    mov edx,eax
    or edx,2048                   /* O_NONBLOCK on our end only */
    mov esi,4                     /* F_SETFL */
    mov edi,r13d
    xor eax,eax
    call fcntl@PLT
    test eax,eax
    js .LtxReject
    lea edi,[r15+8]
    call malloc@PLT
    test rax,rax
    jz .LtxReject
    mov rbx,[rsp+56]
    mov [rbx+8],rax
    mov [rbx+24],r13d
    mov qword ptr [rax],0
    test ebp,ebp
    jz 5f
    mov word ptr [rax+4],1
    mov [rax+6],bp
    mov dword ptr [rbx+28],1      /* POLLIN */
    jmp 6f
5:  mov dword ptr [rbx+28],4      /* POLLOUT */
    mov [rax],r15d
    lea rdi,[rax+8]
    mov rsi,r14
    mov ecx,r15d
    rep movsb
6:  call aui_now_ms
    add rax,5000
    mov [rbx+16],rax
    lea rax,[rip+.LtxStep]
    mov [rbx],rax
    xor eax,eax
    jmp .LtxQueued
.LtxReject:
    mov edi,r13d
    call close@PLT
    mov eax,ebx
.LtxQueued:
    done

/* Drop a slot before calling the application. Nested work can reuse it. */
fn .LtxDrop
    mov edi,[r12+24]
    mov rbx,[r12+8]
    pxor xmm0,xmm0
    movups [r12],xmm0
    movups [r12+16],xmm0
    call close@PLT
    mov rdi,rbx
    call free@PLT
    done

fn .LtxStep
    mov r13,rsi
    mov r14,rcx
    mov ebx,-4
    test edx,edx
    jz .LtxFinished
    mov ebx,-2
    test edx,0x28                 /* POLLERR | POLLNVAL */
    jnz .LtxFinished
    mov r15d,[r13]
    cmp word ptr [r14+28],4
    je .LtxOut
    movzx ebp,word ptr [r13+4]
    shl ebp,12
    lea edx,[rbp+1]
    sub edx,r15d
    lea rsi,[r13+r15+8]
    mov edi,[r14+24]
    call read@PLT
    test rax,rax
    js .LtxReadError
    jz .LtxEOF
    add r15d,eax
    cmp r15d,IO_MAX
    ja .LtxLarge
    mov [r13],r15d
    cmp r15d,ebp
    jbe .LtxYield
    mov rdi,r13
    lea esi,[rbp*2+9]
    call realloc@PLT
    test rax,rax
    jz .LtxFinished
    mov [r14+8],rax
    shl word ptr [rax+4],1
    jmp .LtxYield
.LtxLarge:
    mov ebx,-3
    jmp .LtxFinished
.LtxReadError:
    call __errno_location@PLT
    cmp dword ptr [rax],11
    je .LtxYield
    cmp dword ptr [rax],4
    je .LtxYield
    jmp .LtxFinished
.LtxEOF:
    mov byte ptr [r13+r15+8],0
    lea rdi,[r13+8]
    call aui_utf8_length
    mov ebx,-1
    cmp eax,r15d                 /* also rejects embedded NUL */
    jne .LtxFinished
    jmp .LtxSuccess

.LtxOut:
    mov ebp,[r13+4]
    sub r15d,ebp
    jz .LtxSuccess
    /* Linux x86-64 syscalls. Block SIGPIPE only on the calling thread.
     * Consume only a newly raised signal after EPIPE, retaining the
     * previous mask and any pending SIGPIPE from the host application. */
    mov qword ptr [rsp],4096
    mov eax,14                    /* rt_sigprocmask(SIG_BLOCK) */
    xor edi,edi
    mov rsi,rsp
    lea rdx,[rsp+8]
    mov r10d,8
    syscall
    test eax,eax
    js .LtxFinished
    mov eax,127                   /* rt_sigpending */
    lea rdi,[rsp+16]
    mov esi,8
    syscall
    mov qword ptr [rsp+24],-5     /* fail closed if pending mask unavailable */
    test eax,eax
    js .LtxRestore
    mov eax,1                     /* write */
    mov edi,[r14+24]
    lea rsi,[r13+rbp+8]
    mov edx,r15d
    syscall
    mov [rsp+24],rax
    cmp rax,-32
    jne .LtxRestore
    test dword ptr [rsp+16],4096
    jnz .LtxRestore
    pxor xmm0,xmm0
    movups [rsp+32],xmm0
1:  mov eax,128                   /* rt_sigtimedwait(SIGPIPE, timeout=0) */
    mov rdi,rsp
    xor esi,esi
    lea rdx,[rsp+32]
    mov r10d,8
    syscall
    cmp eax,-4
    je 1b
.LtxRestore:
    mov eax,14
    mov edi,2                     /* SIG_SETMASK */
    lea rsi,[rsp+8]
    xor edx,edx
    mov r10d,8
    syscall
    mov rax,[rsp+24]
    cmp eax,-11
    je .LtxYield
    cmp eax,-4
    je .LtxYield
    test eax,eax
    jle .LtxFinished
    add [r13+4],eax
    cmp eax,r15d
    jne .LtxYield
.LtxSuccess:
    mov ebx,1
.LtxFinished:
    mov rdi,r14
    cmp word ptr [r14+28],4
    je .LtxSent
    movzx ebp,word ptr [r13+6]
    xor r15d,r15d
    test ebx,ebx
    js 1f
    mov dword ptr [r13+4],0
    mov qword ptr [r14+8],0
    mov r15,r13
1:  call .LtxDrop
    mov rdi,r12
    mov esi,ebp
    mov edx,ebx
    mov rcx,r15
    call aui_data_received
    jmp .LtxYield
.LtxSent:
    call .LtxDrop
    mov rdi,r12
    mov esi,ebx
    call aui_data_sent
.LtxYield:
    done

internal aui_io_dispose
    xor esi,esi
    jmp .LtxReap
internal aui_io_cancel
    test esi,esi
    jnz .LtxReap
    ret
fn .LtxReap
    mov ebp,esi
    lea rbx,[r12+WAIT_BASE+32]
    lea r13,[r12+WAIT_BASE+32*WAIT_N]
    lea r14,[rip+.LtxStep]
1:  cmp [rbx],r14
    jne 3f
    test ebp,ebp
    jz 2f
    cmp word ptr [rbx+28],1
    jne 3f
    mov rax,[rbx+8]
    cmp [rax+6],bp
    jne 3f
2:  mov rdi,rbx
    call .LtxDrop
3:  add rbx,32
    cmp rbx,r13
    jb 1b
    done
