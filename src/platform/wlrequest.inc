/* Constructor interface in rdx, arguments in consecutive 8-byte slots. */
.macro req op,new=0,drop=0,version=1
    mov esi,\op
.if !\new
    xor edx,edx
.endif
    mov ecx,\version
    mov r8d,\drop
    mov r9,rsp
    call wl_proxy_marshal_array_flags@PLT
.endm
.macro listen table,data=r12
    mov rdi,rax
    lea rsi,[rip+\table]
    mov rdx,\data
    call wl_proxy_add_listener@PLT
.endm
.macro construct parent,op,iface,dest,fail
    mov rdi,[r12+\parent]
    mov qword ptr [rsp],0
    lea rdx,[rip+\iface]
    req \op,1
    test rax,rax
    jz \fail
    mov [r12+\dest],rax
.endm
