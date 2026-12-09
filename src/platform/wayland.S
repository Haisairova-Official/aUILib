/* Linux SysV. Protocol v1 descriptions live in RELRO, never in writable code.
 * wl_proxy_marshal_flags is variadic: no vector arguments, AL must be zero. */
.intel_syntax noprefix
#include "../abi.inc"
#include "wayland.inc"
.macro marshal
    xor eax,eax
    call wl_proxy_marshal_flags@PLT
.endm
/* v1 request, no constructor, optional object already in r9. */
.macro request op,drop=0
    mov esi,\op
    xor edx,edx
    mov ecx,1
    mov r8d,\drop
    marshal
.endm
begin_aui aui_wl_clear
    mov r12,rdi
    cmp qword ptr [r12+EFFECT],0
    je .Lclear_done
    cmp dword ptr [r12+PROVIDER],2
    jne 1f
    mov rdi,[r12+KDE]
    mov r9,[r12+SURFACE]
    request 1
    mov rdi,[r12+EFFECT]
    request 2,1
    jmp 2f
1:  mov rdi,[r12+EFFECT]
    request 0,1
2:  pxor xmm0,xmm0
    movdqu [r12+EFFECT],xmm0
    mov qword ptr [r12+PROVIDER],0
    mov dword ptr [r12+HEIGHT],0
.Lclear_done:
    end_aui aui_wl_clear

begin_aui aui_wl_capabilities
    cmp [rdi+EXT],rsi
    jne 1f
    mov [rdi+CAPS],edx
    test dl,1
    jnz 1f
    cmp dword ptr [rdi+PROVIDER],1
    jne 1f
    call aui_wl_clear
1:  end_aui aui_wl_capabilities

begin_aui aui_wl_global
    test rdi,rdi
    jz .Lglobal_done
    test rsi,rsi
    jz .Lglobal_done
    test rcx,rcx
    jz .Lglobal_done
    test r8d,r8d
    jz .Lglobal_done
    mov r12,rdi
    mov r13,rsi
    mov ebx,edx
    mov r14,rcx
    cmp qword ptr [r12+EXT],0
    jne .Ltry_kde
    mov rdi,r14
    lea rsi,[rip+.Lext_name]
    mov ecx,.Lext_len
    repe cmpsb
    jne .Ltry_kde
    lea r15,[rip+.Lext_manager]
    xor ebp,ebp
    jmp .Lbind
.Ltry_kde:
    cmp qword ptr [r12+KDE],0
    jne .Lglobal_done
    mov rdi,r14
    lea rsi,[rip+.Lkde_name]
    mov ecx,.Lkde_len
    repe cmpsb
    jne .Lglobal_done
    lea r15,[rip+.Lkde_manager]
    mov ebp,8
.Lbind:
    mov rdi,r13
    xor esi,esi
    mov rdx,r15
    mov ecx,1
    xor r8d,r8d
    mov r9d,ebx
    mov rax,[r15]
    mov [rsp],rax
    mov qword ptr [rsp+8],1
    mov qword ptr [rsp+16],0
    marshal
    test rax,rax
    jz .Lglobal_done
    mov [r12+rbp],rax
    test ebp,ebp
    jz 1f
    mov [r12+KDE_ID],ebx
    jmp .Lglobal_done
1:  mov rdi,rax
    lea rsi,[rip+.Llistener]
    mov rdx,r12
    call wl_proxy_add_listener@PLT
    test eax,eax
    jnz 2f
    mov [r12+EXT_ID],ebx
    jmp .Lglobal_done
2:  mov rdi,[r12+EXT]
    request 0,1
    mov qword ptr [r12+EXT],0
.Lglobal_done:
    end_aui aui_wl_global

begin_aui aui_wl_remove
    test rdi,rdi
    jz .Lremove_done
    mov r12,rdi
    mov ebx,esi
    cmp qword ptr [r12+EXT],0
    je .Lkde_remove
    cmp ebx,[r12+EXT_ID]
    jne .Lkde_remove
    cmp dword ptr [r12+PROVIDER],1
    jne 1f
    call aui_wl_clear
1:  mov rdi,[r12+EXT]
    request 0,1
    mov qword ptr [r12+EXT],0
    mov dword ptr [r12+EXT_ID],0
    mov dword ptr [r12+CAPS],0
.Lkde_remove:
    cmp qword ptr [r12+KDE],0
    je .Lremove_done
    cmp ebx,[r12+KDE_ID]
    jne .Lremove_done
    cmp dword ptr [r12+PROVIDER],2
    jne 2f
    mov rdi,r12
    call aui_wl_clear
2:  mov rdi,[r12+KDE]
    call wl_proxy_destroy@PLT
    mov qword ptr [r12+KDE],0
    mov dword ptr [r12+KDE_ID],0
.Lremove_done:
    end_aui aui_wl_remove

.section .text.aui_wl_available,"ax",@progbits
.globl aui_wl_available
.type aui_wl_available,@function
aui_wl_available:
    xor eax,eax
    test rdi,rdi
    jz 2f
    cmp qword ptr [rdi+EXT],0
    je 1f
    test byte ptr [rdi+CAPS],1
    jz 1f
    inc eax
    ret
1:  cmp qword ptr [rdi+KDE],0
    setne al
    add eax,eax
2:  ret
.size aui_wl_available,.-aui_wl_available

begin_aui aui_wl_apply
    mov r12,rdi
    test r12,r12
    jz .Lfail
    test r9d,r9d
    jz .Ldisable
    mov r13,rsi
    mov r14,rdx
    mov ebx,ecx
    mov ebp,r8d
    test r13,r13
    jz .Ldisable
    test r14,r14
    jz .Ldisable
    test ebx,ebx
    jle .Ldisable
    test ebp,ebp
    jle .Ldisable
    call aui_wl_available
    test eax,eax
    jz .Ldisable
    mov r15d,eax
    cmp [r12+PROVIDER],eax
    jne .Lreplace
    cmp [r12+SURFACE],r14
    jne .Lreplace
    cmp qword ptr [r12+EFFECT],0
    je .Lregion
    cmp ebx,[r12+WIDTH]
    jne .Lregion
    cmp ebp,[r12+HEIGHT]
    je .Lsuccess
    jmp .Lregion
.Lreplace:
    mov rdi,r12
    call aui_wl_clear
.Lregion:
    mov rdi,r13
    call wl_proxy_get_version@PLT
    mov ecx,eax
    mov rdi,r13
    mov esi,1
    mov rdx,[rip+wl_region_interface@GOTPCREL]
    xor r8d,r8d
    xor r9d,r9d
    marshal
    test rax,rax
    jz .Ldisable
    mov r13,rax
    cmp qword ptr [r12+EFFECT],0
    jne .Ladd
    mov rdi,[r12+EXT]
    lea rdx,[rip+.Lext_surface]
    mov esi,1
    cmp r15d,1
    je 1f
    mov rdi,[r12+KDE]
    lea rdx,[rip+.Lkde_surface]
    xor esi,esi
1:  mov ecx,1
    xor r8d,r8d
    xor r9d,r9d
    mov [rsp],r14
    marshal
    test rax,rax
    jz .Lrelease
    mov [r12+EFFECT],rax
    mov [r12+PROVIDER],r15d
    mov [r12+SURFACE],r14
.Ladd:
    mov rdi,r13
    call wl_proxy_get_version@PLT
    mov ecx,eax
    mov rdi,r13
    mov esi,1
    xor edx,edx
    xor r8d,r8d
    xor r9d,r9d
    mov qword ptr [rsp],0
    mov [rsp+8],rbx
    mov [rsp+16],rbp
    marshal
    mov rdi,[r12+EFFECT]
    mov r9,r13
    request 1
    cmp r15d,2
    jne 2f
    mov rdi,[r12+EFFECT]
    request 0
2:  mov [r12+WIDTH],ebx
    mov [r12+HEIGHT],ebp
.Lrelease:
    mov rdi,r13
    call wl_proxy_get_version@PLT
    mov ecx,eax
    mov rdi,r13
    xor esi,esi
    xor edx,edx
    mov r8d,1
    marshal
    cmp qword ptr [r12+EFFECT],0
    je .Lfail
.Lsuccess:
    mov eax,1
    jmp .Lresult
.Ldisable:
    mov rdi,r12
    call aui_wl_clear
.Lfail:
    xor eax,eax
.Lresult:
    end_aui aui_wl_apply

begin_aui aui_wl_dispose
    mov r12,rdi
    test r12,r12
    jz 1f
    call aui_wl_clear
    mov rdi,r12
    mov esi,[r12+EXT_ID]
    call aui_wl_remove
    mov rdi,r12
    mov esi,[r12+KDE_ID]
    call aui_wl_remove
1:  end_aui aui_wl_dispose
