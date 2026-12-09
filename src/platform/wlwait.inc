/* Optional multi-fd wait. The private connection is dispatched first:
 * focus loss and key releases win ties against timer expiration.
 * Snapshot identity prevents firing an old readiness result after reuse.
 * Slot callback(window, context, revents, slot); zero revents = timeout.
 * A live slot has a non-null callback. A zero deadline never expires. */
.text
internal aui_now_ms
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

/* (window, timeout_ms) -> -1 lost, 0 timeout, 1 dispatched. */
internal aui_wait_once
    push rbx
    push rbp
    push r12
    push r13
    push r14
    push r15
    sub rsp,280
    mov r12,rdi
    mov ebp,esi
    mov rdi,[r12]
    call wl_display_get_fd@PLT
    mov [rsp],eax
    call aui_now_ms
    mov r15,rax
    movsxd r14,ebp
    add r14,rax
.Lprepare:
    mov dword ptr [rsp+4],1
    mov rdi,[r12]
    call wl_display_flush@PLT
    test eax,eax
    jns 1f
    call __errno_location@PLT
    cmp dword ptr [rax],11
    jne .LioLost
    or word ptr [rsp+4],4
1:  xor ebx,ebx
    lea r13,[r12+WAIT_BASE]
    mov edx,-1
    test ebp,ebp
    js .Lslot
    mov rdx,r14
    sub rdx,r15
    jns .Lslot
    xor edx,edx
.Lslot:
    mov qword ptr [rsp+rbx*8+8],-1
    mov rax,[r13]
    mov [rsp+rbx*8+80],rax
    test rax,rax
    jz .LnextSlot
    mov rax,[r13+8]
    mov [rsp+rbx*8+144],rax
    mov rax,[r13+24]
    mov [rsp+rbx*8+8],rax
    mov rax,[r13+16]
    test rax,rax
    jz .LnextSlot
    sub rax,r15
    jns 2f
    xor eax,eax
2:  cmp rax,0x7fffffff
    ja .LnextSlot
    cmp eax,edx
    cmovb edx,eax
.LnextSlot:
    add r13,32
    inc ebx
    cmp ebx,WAIT_N
    jb .Lslot
    mov rdi,rsp
    mov esi,WAIT_N+1
    call poll@PLT
    test eax,eax
    jns .LioReady
    call __errno_location@PLT
    cmp dword ptr [rax],4
    jne .LioLost
    call aui_now_ms
    mov r15,rax
    test ebp,ebp
    js .Lprepare
    cmp rax,r14
    jb .Lprepare
    xor eax,eax
    jmp .LioEnd
.LioReady:
    xor ebp,ebp
    test word ptr [rsp+6],1
    jz 3f
    mov rdi,[r12]
    call wl_display_dispatch@PLT
    test eax,eax
    js .LioLost
    mov ebp,1
    jmp 4f
3:  test word ptr [rsp+6],0x38
    jnz .LioLost
4:  test word ptr [rsp+6],4
    jz 5f
    mov rdi,[r12]
    call wl_display_flush@PLT
    test eax,eax
    jns 5f
    call __errno_location@PLT
    cmp dword ptr [rax],11
    jne .LioLost
5:  call aui_now_ms
    mov r15,rax
    xor ebx,ebx
    lea r13,[r12+WAIT_BASE]
.Lfire:
    mov rax,[r13]
    test rax,rax
    jz .Ladvance
    cmp rax,[rsp+rbx*8+80]
    jne .Ladvance
    mov rsi,[r13+8]
    cmp rsi,[rsp+rbx*8+144]
    jne .Ladvance
    mov ecx,[r13+24]
    cmp ecx,[rsp+rbx*8+8]
    jne .Ladvance
    movzx edx,word ptr [rsp+rbx*8+14]
    mov rcx,[r13+16]
    test rcx,rcx
    jz 6f
    cmp r15,rcx
    jb 6f
    xor edx,edx
    jmp 7f
6:  test edx,edx
    jz .Ladvance
7:  mov rcx,r13
    mov rdi,r12
    call rax
    mov ebp,1
.Ladvance:
    add r13,32
    inc ebx
    cmp ebx,WAIT_N
    jb .Lfire
    mov eax,ebp
    jmp .LioEnd
.LioLost:
    mov eax,-1
.LioEnd:
    add rsp,280
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbp
    pop rbx
    ret
