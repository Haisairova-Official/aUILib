/* Linux x86-64. One repeat per seat. Wait slot 0 holds the active key
 * as its context. Absolute monotonic deadlines carry the fractional part
 * of 1000/rate; a late caller receives at most one repeat per wakeup. */
.intel_syntax noprefix
#include "../abi.inc"
#include "wlstate.inc"
.equ TIMER,WAIT_BASE
.equ KEY,TIMER+8
.equ DUE,TIMER+16
.text
internal aui_repeat_info
    test edx,edx
    jle .Ldisable
    test ecx,ecx
    js .Ldisable
    /* Millisecond clock: never spin for sub-millisecond intervals. */
    mov eax,1000
    cmp edx,eax
    cmova edx,eax
    mov [rdi+R_RATE],edx
    mov [rdi+R_DELAY],ecx
    cmp qword ptr [rdi+TIMER],0
    je .Lret
    mov dword ptr [rdi+R_REMAINDER],0
    cmp dword ptr [rdi+R_TICKED],0
    je .Lfirst
    push rdi
    call aui_now_ms
    pop rdi
    mov [rdi+DUE],rax
    jmp .Ladvance
.Ldisable:
    mov dword ptr [rdi+R_RATE],0
.Lstop:
    mov qword ptr [rdi+TIMER],0
.Lret:
    ret

/* (window, xkb_keycode, down), called only for real key events. */
internal aui_repeat_key
    cmp edx,1
    je .Lpress
    cmp esi,[rdi+KEY]
    jne .Lret
    jmp .Lstop
fn .Lpress
    cmp dword ptr [r12+R_RATE],0
    je 1f
#ifdef AUI_PLATFORM_WLIME
    cmp dword ptr [r12+R_COMPOSING],0
    jne 1f
#endif
    mov ebx,esi
    mov rdi,[r12+XKB]
    test rdi,rdi
    jz 1f
    call xkb_state_get_keymap@PLT
    mov rdi,rax
    mov esi,ebx
    call xkb_keymap_key_repeats@PLT
    test eax,eax
    jz 1f
    call aui_now_ms
    mov [r12+R_START],rax
    mov dword ptr [r12+R_TICKED],0
    mov dword ptr [r12+R_REMAINDER],0
    mov [r12+KEY],rbx
    mov qword ptr [r12+TIMER+24],-1
    lea rax,[rip+.Ltick]
    mov [r12+TIMER],rax
    mov rdi,r12
    call .Lfirst
1:  done
.Lfirst:
    mov eax,[rdi+R_DELAY]
    add rax,[rdi+R_START]
    jnz 1f
    inc eax
1:  mov [rdi+DUE],rax
    ret

fn .Ltick
    mov ebx,esi
    mov rdi,[r12+XKB]
    test rdi,rdi
    jz 2f
    mov rdi,r12
    mov esi,6
    call aui_queue_event
    cmp dword ptr [rax],6
    jne 2f
    mov r13,rax
    mov dword ptr [r13+12],2
    /* Never copy the original input serial onto a synthetic key. */
    mov dword ptr [r13+28],0
    mov rdi,[r12+XKB]
    mov esi,ebx
    call xkb_state_key_get_one_sym@PLT
    mov [r13+16],eax
    mov rdi,[r12+XKB]
    mov esi,ebx
    call xkb_state_key_get_utf32@PLT
    mov [r13+24],eax
    mov dword ptr [r12+R_TICKED],1
    mov rdi,r12
    call .Ladvance
    call aui_now_ms
    cmp [r12+DUE],rax
    ja 1f
    mov [r12+DUE],rax
    mov dword ptr [r12+R_REMAINDER],0
    mov rdi,r12
    call .Ladvance
    jmp 1f
2:  mov qword ptr [r12+TIMER],0
1:  done
.Ladvance:
    mov eax,[rdi+R_REMAINDER]
    add eax,1000
    xor edx,edx
    div dword ptr [rdi+R_RATE]
    mov [rdi+R_REMAINDER],edx
    add [rdi+DUE],rax
    ret
