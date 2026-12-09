.intel_syntax noprefix
#include "../abi.inc"
#include "wlstate.inc"
#include "wlrequest.inc"
#include "wlgroup_popup.inc"
.section .text.aui_window_popup,"ax",@progbits
.globl aui_window_popup
.type aui_window_popup,@function
aui_window_popup:
    test rdi,rdi
    jz .Lbad
    test rsi,rsi
    jz .Lbad
    mov eax,[rdi+WIDTH]
    sub eax,[rsi]
    jb .Lbad
    mov r8d,[rsi+8]
    test r8d,r8d
    jle .Lbad
    cmp r8d,eax
    ja .Lbad
    mov eax,[rdi+HEIGHT]
    sub eax,[rsi+4]
    jb .Lbad
    mov r8d,[rsi+12]
    test r8d,r8d
    jle .Lbad
    cmp r8d,eax
    ja .Lbad
    mov r8,rdi
    mov r9,rsi
    xor edi,edi
    xor esi,esi
    jmp aui_group_create
.Lbad:
    xor eax,eax
    ret
.size aui_window_popup,.-aui_window_popup

.text
internal aui_popup_setup
fn .Lsetup
    mov r13,rsi
    mov rdi,[r12+WM]
    mov qword ptr [rsp],0
    lea rdx,[rip+aui_group_positioner]
    req 1,1
    test rax,rax
    jz .Lfailed
    mov r14,rax
    mov eax,[r12+WIDTH]
    mov [rsp],eax
    mov eax,[r12+HEIGHT]
    mov [rsp+8],eax
    mov rdi,r14
    req 1
    mov eax,[r13]
    mov [rsp],eax
    mov eax,[r13+4]
    mov [rsp+8],eax
    mov eax,[r13+8]
    mov [rsp+16],eax
    mov eax,[r13+12]
    mov [rsp+24],eax
    mov rdi,r14
    req 2
    /* Open below the anchor and allow the compositor to flip or slide. */
    mov dword ptr [rsp],6
    mov rdi,r14
    req 3
    mov dword ptr [rsp],8
    mov rdi,r14
    req 4
    mov dword ptr [rsp],15
    mov rdi,r14
    req 5
    mov rax,[r12+WG_PARENT]
    mov rax,[rax+XDG]
    mov [rsp+8],rax
    mov [rsp+16],r14
    construct XDG,2,aui_group_popup,TOP,.Ldrop
.Ldrop:
    mov rdi,r14
    req 0,0,1
    mov rax,[r12+TOP]
    test rax,rax
    jz .Lfailed
    listen .Lpopup_listener
    test eax,eax
    sete al
    movzx eax,al
    jmp .Lfinish
.Lfailed:
    xor eax,eax
.Lfinish:
    done
.Lpopup_configure:
    test r8d,r8d
    jle 1f
    test r9d,r9d
    jle 1f
    mov [rdi+WIDTH],r8d
    mov [rdi+HEIGHT],r9d
1:  ret
.Lpopup_done:
    mov dword ptr [rdi+CLOSED],1
    ret
