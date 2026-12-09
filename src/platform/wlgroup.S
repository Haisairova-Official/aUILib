/* Optional lifetime of a Wayland family. Each window has independent proxies
 * and keeps the parent's display alive until its handle is destroyed. */
.intel_syntax noprefix
#include "../abi.inc"
#include "wlstate.inc"
.hidden aui_group_create
.globl aui_window_child, aui_window_parent
.section .text.aui_window_child,"ax",@progbits
.type aui_window_child,@function
aui_window_child:
    test rdi,rdi
    jz 1f
    mov rax,rdi
    mov rdi,rsi
    mov rsi,rdx
    mov edx,ecx
    mov ecx,r8d
    mov r8,rax
    xor r9d,r9d
    jmp aui_group_create
1:  xor eax,eax
    ret
.size aui_window_child,.-aui_window_child
.section .text.aui_window_parent,"ax",@progbits
.type aui_window_parent,@function
aui_window_parent:
    test rdi,rdi
    jz 1f
    mov rax,[rdi+WG_PARENT]
    test rax,rax
    jz 1f
    cmp byte ptr [rax+WG_RETIRED],0
    je 2f
1:  xor eax,eax
2:  ret
.size aui_window_parent,.-aui_window_parent
.text
internal aui_group_connect
    test rsi,rsi
    jnz 1f
    xor edi,edi
    jmp wl_display_connect@PLT
1:  cmp byte ptr [rsi+WG_MAPPED],0
    je .Lbad
    cmp dword ptr [rsi+CLOSED],0
    jne .Lbad
#ifdef AUI_PLATFORM_WLPOPUP
    test rdx,rdx
    jz 3f
    mov rcx,[rsi+WG_CHILD]
2:  test rcx,rcx
    jz 4f
    cmp byte ptr [rcx+WG_POPUP],0
    jne .Lbad
    mov rcx,[rcx+WG_NEXT]
    jmp 2b
3:  cmp byte ptr [rsi+WG_POPUP],0
    jne .Lbad
    jmp 5f
4:  mov byte ptr [rdi+WG_POPUP],1
#endif
5:  mov rax,[rsi+WG_CHILD]
    mov [rdi+WG_NEXT],rax
    mov [rdi+WG_PARENT],rsi
    mov [rsi+WG_CHILD],rdi
    mov rax,[rsi+DISPLAY]
    ret
.Lbad:
    xor eax,eax
    ret

/* Mark descendants closed without recursive callbacks or dangling handles. */
internal aui_group_retire
    mov rdx,[rdi+WG_CHILD]
    test rdx,rdx
    jz 5f
    mov byte ptr [rdi+WG_RETIRED],1
    mov dword ptr [rdi+CLOSED],1
1:  mov dword ptr [rdx+CLOSED],1
    mov rcx,[rdx+WG_CHILD]
    test rcx,rcx
    jnz 3f
2:  mov rcx,[rdx+WG_NEXT]
    test rcx,rcx
    jnz 3f
    mov rdx,[rdx+WG_PARENT]
    cmp rdx,rdi
    jne 2b
    xor eax,eax
    ret
3:  mov rdx,rcx
    jmp 1b
5:  mov eax,1
    ret

/* When siblings remain, destroy protocol objects on the wire, top down.
 * A v1 registry, seat, compositor and shm lack protocol destructors. */
internal aui_group_drop
    cmp qword ptr [rdx+WG_PARENT],0
    je .Llocal
    cmp esi,WM
    je .Ldestroy
    cmp esi,VP
    jb .Llocal
    cmp esi,PTRDEV
    jb .Ldestroy
    cmp esi,CUR
    je .Ldestroy
#ifdef AUI_PLATFORM_WLREPEAT
    cmp dword ptr [rdx+SEAT_VERSION],3
    jb .Llocal
    cmp esi,PTRDEV
    sete sil
    movzx esi,sil
    jmp 1f
#endif
.Llocal:
    jmp wl_proxy_destroy@PLT
.Ldestroy:
    xor esi,esi
1:  xor edx,edx
    mov ecx,1
    mov r8d,1
    xor r9d,r9d
    jmp wl_proxy_marshal_array_flags@PLT

internal aui_group_release
    mov rax,[rdi+WG_PARENT]
    test rax,rax
    jnz 1f
    mov rdi,[rdi+DISPLAY]
    test rdi,rdi
    jz 4f
    jmp wl_display_disconnect@PLT
1:  lea rcx,[rax+WG_CHILD]
2:  mov rdx,[rcx]
    cmp rdx,rdi
    je 3f
    lea rcx,[rdx+WG_NEXT]
    jmp 2b
3:  mov rdx,[rdi+WG_NEXT]
    mov [rcx],rdx
    cmp qword ptr [rax+WG_CHILD],0
    jne .Lflush
    cmp byte ptr [rax+WG_RETIRED],0
    je .Lflush
    mov rdi,rax
    jmp aui_window_destroy
.Lflush:
    mov rdi,[rdi+DISPLAY]
    jmp wl_display_flush@PLT
4:  ret
