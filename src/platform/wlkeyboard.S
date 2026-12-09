/* Optional XKB keyboard listener. */
.intel_syntax noprefix
#include "../abi.inc"
#include "wlstate.inc"
.section .data.rel.ro,"aw"
.balign 8
.hidden aui_key_listener
.globl aui_key_listener
aui_key_listener: .quad .Lmap,.Lnoop,.Lblur,.Lkey,.Lmods
#ifdef AUI_PLATFORM_WLREPEAT
    .quad aui_repeat_info
#endif
.text
.hidden aui_queue_event
.Lnoop:
#ifdef AUI_PLATFORM_WLGROUP
    cmp rcx,[rdi+SURF]
    sete byte ptr [rdi+WG_KEY]
#ifdef AUI_PLATFORM_WLCLIPBOARD
    je aui_clip_focus
#endif
#endif
    ret
.Lblur:
#ifdef AUI_PLATFORM_WLGROUP
    cmp rcx,[rdi+SURF]
    jne .Lignore
    mov byte ptr [rdi+WG_KEY],0
#endif
#ifdef AUI_PLATFORM_WLREPEAT
    mov qword ptr [rdi+WAIT_BASE],0
#endif
#ifdef AUI_PLATFORM_WLCLIPBOARD
    push rdi
    call aui_clip_blur
    pop rdi
#endif
    mov dword ptr [rdi+MODS],0
    mov esi,7
    jmp aui_queue_event
fn .Lmap
#ifdef AUI_PLATFORM_WLREPEAT
    mov qword ptr [rdi+WAIT_BASE],0
#endif
    mov ebx,ecx
    mov ebp,r8d
    mov r15d,edx
    mov dword ptr [r12+MODS],0
    xor edi,edi
    xchg rdi,[r12+XKB]
    call xkb_state_unref@PLT
    cmp r15d,1
    jne 4f
    cmp ebp,2
    jb 4f
    xor edi,edi
    mov esi,ebp
    mov edx,1
    mov ecx,2
    mov r8d,ebx
    xor r9d,r9d
    call mmap@PLT
    cmp rax,-1
    je 4f
    mov r13,rax
    xor edi,edi
    call xkb_context_new@PLT
    test rax,rax
    jz 3f
    mov r14,rax
    mov rdi,rax
    mov rsi,r13
    lea edx,[rbp-1]
    mov ecx,1
    xor r8d,r8d
    call xkb_keymap_new_from_buffer@PLT
    mov r15,rax
    mov rdi,r14
    call xkb_context_unref@PLT
    test r15,r15
    jz 3f
    mov rdi,r15
    call xkb_state_new@PLT
    mov [r12+XKB],rax
    mov rdi,r15
    call xkb_keymap_unref@PLT
3:  mov rdi,r13
    mov esi,ebp
    call munmap@PLT
4:  mov edi,ebx
    call close@PLT
    done
fn .Lmods
#ifdef AUI_PLATFORM_WLGROUP
    cmp byte ptr [r12+WG_KEY],0
    je 1f
#endif
    mov eax,ecx
    or eax,r8d
    or eax,r9d
    mov [r12+MODS],eax
    mov rdi,[r12+XKB]
    test rdi,rdi
    jz 1f
    mov eax,[rsp+128]
    mov [rsp],eax
    mov esi,ecx
    mov edx,r8d
    mov ecx,r9d
    xor r8d,r8d
    xor r9d,r9d
    call xkb_state_update_mask@PLT
1:  done
#ifdef AUI_PLATFORM_WLGROUP
.Lignore: ret
#endif
fn .Lkey
#ifdef AUI_PLATFORM_WLGROUP
    cmp byte ptr [r12+WG_KEY],0
    je 1f
#endif
#ifdef AUI_PLATFORM_WLCLIPBOARD
    cmp r9d,1
    jne 2f
    mov [rdi+CLIP_SERIAL],edx
2:
#endif
    mov ebp,edx
    mov esi,6
    call aui_queue_event
    mov r13,rax
    cmp dword ptr [rax],6
    jne 1f
    mov [rax+28],ebp
    mov [rax+12],r9d
    mov rdi,[r12+XKB]
    test rdi,rdi
    jz 1f
    lea ebx,[r8+8]
    mov esi,ebx
    call xkb_state_key_get_one_sym@PLT
    mov [r13+16],eax
    mov rdi,[r12+XKB]
    mov esi,ebx
    call xkb_state_key_get_utf32@PLT
    mov [r13+24],eax
#ifdef AUI_PLATFORM_WLREPEAT
    mov rdi,r12
    mov esi,ebx
    mov edx,[r13+12]
    call aui_repeat_key
#endif
1:  done
