/* Optional decoration handshake. Bind v1 before the first buffer. */
.intel_syntax noprefix
#include "../abi.inc"
#include "wlstate.inc"
#include "wlrequest.inc"
#include "wldecoration.inc"

internal aui_dec_global
    cmp qword ptr [rdi+TOP],0
    jne .Lret
    cmp qword ptr [rdi+D_MANAGER],0
    jne .Lret
    cmp byte ptr [rdx],'z'
    jne .Lret
fn .Lbind
    mov ebx,esi
    mov rdi,rdx
    lea rsi,[rip+.Lmanager_name]
    call strcmp@PLT
    test eax,eax
    jnz 1f
    mov rdi,[r12+REG]
    lea rdx,[rip+.Lmanager]
    mov rax,[rdx]
    mov [rsp],rbx
    mov [rsp+8],rax
    mov qword ptr [rsp+16],1
    mov qword ptr [rsp+24],0
    req 0,1
    mov [r12+D_MANAGER],rax
    mov [r12+D_ID],ebx
1:  done
.Lret: ret

internal aui_dec_attach
fn .Lattach
    mov eax,1
    mov rdi,[r12+D_MANAGER]
    test rdi,rdi
    jz 1f
    mov rax,[r12+TOP]
    mov [rsp+8],rax
    construct D_MANAGER,1,.Ldecoration,D_PROTO,1f
    listen .Llistener
    test eax,eax
    js 2f
    mov rdi,[r12+D_PROTO]
    mov qword ptr [rsp],2
    req 1
    mov eax,1
    jmp 1f
2:  xor eax,eax
1:  done

/* Removing the manager does not invalidate an existing decoration. */
internal aui_dec_remove
    cmp esi,[rdi+D_ID]
    jne .Lret
    jmp .Lmanager_drop
internal aui_dec_dispose
    mov rax,[rdi+D_PROTO]
    test rax,rax
    jz .Lmanager_drop
    mov qword ptr [rdi+D_PROTO],0
    push rdi
    mov rdi,rax
    req 0,0,1
    pop rdi
.Lmanager_drop:
    mov dword ptr [rdi+D_ID],0
    xor eax,eax
    xchg rax,[rdi+D_MANAGER]
    test rax,rax
    jz .Lret
    mov rdi,rax
    sub rsp,8
    req 0,0,1
    add rsp,8
    ret

/* Cache mode and toplevel states independently until xdg_surface.configure. */
.Lconfigure_mode:
    lea eax,[rdx-1]
    cmp eax,1
    ja .Lret
    and dword ptr [rdi+D_PENDING],-4
    or [rdi+D_PENDING],edx
    ret
internal aui_dec_toplevel
    test edx,edx
    jle 1f
    mov [rdi+WIDTH],edx
1:  test ecx,ecx
    jle 2f
    mov [rdi+HEIGHT],ecx
2:  mov eax,[rdi+D_PENDING]
    and eax,3
    test r8,r8
    jz .Lstore
    mov rcx,[r8]
    mov rdx,[r8+16]
    shr rcx,2
    jz .Lstore
.Lstate:
    mov esi,[rdx]
    cmp esi,1
    jne 1f
    or eax,4
1:  cmp esi,2
    jne 2f
    or eax,8
2:  cmp esi,4
    jne 3f
    or eax,16
3:  add rdx,4
    dec rcx
    jnz .Lstate
.Lstore:
    mov [rdi+D_PENDING],eax
    ret

begin_aui aui_window_decoration
    test rdi,rdi
    jz .Linvalid
    mov r12,rdi
#ifdef AUI_PLATFORM_WLPOPUP
    cmp byte ptr [r12+WG_POPUP],0
    jne .Linvalid
#endif
    cmp qword ptr [r12+TOP],0
    je .Linvalid
    cmp esi,-1
    je .Lquery
    cmp esi,2
    ja .Linvalid
    mov ecx,[r12+D_POLICY]
    mov [r12+D_POLICY],esi
    mov rdi,[r12+D_PROTO]
    test rdi,rdi
    jz .Lquery
    cmp ecx,1
    sete cl
    cmp esi,1
    sete al
    cmp cl,al
    je .Lquery
    mov ecx,2
    movzx eax,al
    sub ecx,eax
    mov [rsp],ecx
    req 1
.Lquery:
    mov eax,[r12+D_APPLIED]
    cmp qword ptr [r12+D_PROTO],0
    je .Lpolicy
    or eax,32
    test eax,3
    jnz .Lpolicy
    or eax,64
    jmp .Ldone
.Lpolicy:
    and eax,-2
    test eax,10
    jnz .Ldone
    cmp dword ptr [r12+D_POLICY],2
    je .Ldone
    or eax,1
    jmp .Ldone
.Linvalid:
    mov eax,-1
.Ldone:
    end_aui aui_window_decoration
