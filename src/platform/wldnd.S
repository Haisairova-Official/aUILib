/* COPY-only drag and drop. The offer receiving bytes is distinct from
 * the live hover offer so a late leave cannot abort an accepted drop. */
.intel_syntax noprefix
#include "../abi.inc"
#include "wlstate.inc"
#include "wlrequest.inc"
.text
.globl aui_drag_target
.type aui_drag_target,@function
aui_drag_target:
    xor eax,eax
    test rdi,rdi
    jz 1f
    cmp esi,3
    ja 2f
    mov [rdi+DRAG_ACCEPT],esi
    cmp qword ptr [rdi+DATA_DEVICE],0
    setne al
1:  ret
2:  mov eax,-1
    ret
.size aui_drag_target,.-aui_drag_target

begin_aui aui_drag_start
    xor eax,eax
    test rdi,rdi
    jz .Lend
    test ecx,ecx
    jz .Lend
    cmp [rdi+SERIAL],ecx
    jne .Lend
    cmp qword ptr [rdi+DATA_DEVICE],0
    je .Lend
    mov eax,-1
    test rdx,rdx
    jz .Lend
    lea r8d,[rsi-1]
    cmp r8d,1
    ja .Lend
    mov r12,rdi
    mov ebx,ecx
    mov ebp,esi
    mov r13,rdx
    cmp qword ptr [rdi+DRAG_SRC],0
    je 1f
    mov eax,-5
    cmp dword ptr [rdi+DATA_VER],3
    jae .Lend
    /* Legacy peers have no finished notification. A new press is the
     * point at which an old, unacknowledged source can be retired. */
    xor edi,edi
    xchg rdi,[r12+DRAG_SRC]
    call aui_source_drop
1:  mov rdi,r12
    mov rsi,r13
    mov edx,1
    cmp ebp,1
    je 2f
    mov edx,4
2:  call aui_source_make
    test rax,rax
    js .Lend
    mov [r12+DRAG_SRC],rax
    mov r14,[rax]
    cmp dword ptr [r12+DATA_VER],3
    jb 3f
    mov dword ptr [rsp],1
    mov rdi,r14
    req 2
3:  mov [rsp],r14
    mov rax,[r12+SURF]
    mov [rsp+8],rax
    mov qword ptr [rsp+16],0
    mov [rsp+24],ebx
    mov rdi,[r12+DATA_DEVICE]
    req 0
    mov dword ptr [r12+SERIAL],0
    mov eax,1
.Lend:
    end_aui aui_drag_start

internal aui_drag_performed
internal aui_drag_action
    /* A performed drop is not a terminal event. COPY is the only action. */
    ret
internal aui_drag_cancel
    mov esi,19
    jmp .Lterminal
internal aui_drag_finished
    mov esi,18
fn .Lterminal
    mov rdi,[r12+8]
    cmp [rdi+DRAG_SRC],r12
    jne 1f
    mov qword ptr [rdi+DRAG_SRC],0
    call aui_queue_event
    xor edx,edx
    cmp dword ptr [r12+20],4
    sete dl
    inc edx
    mov [rax+16],edx
1:  mov rdi,r12
    call aui_source_drop
    done

/* Convert signed wl_fixed coordinates to framebuffer pixels. */
.Lxy:
    mov ecx,[rdi+SCALE]
    movsxd rax,r8d
    imul rax,rcx
    cqo
    mov esi,30720
    idiv rsi
    mov [rdi+DRAG_POS],eax
    movsxd rax,r9d
    imul rax,rcx
    cqo
    idiv rsi
    mov [rdi+DRAG_POS+4],eax
    ret

internal aui_drag_enter
fn .Lenter
#ifdef AUI_PLATFORM_WLGROUP
    cmp rcx,[r12+SURF]
    je 9f
    mov dword ptr [r12+DRAG_ACTIVE],0
    xor edi,edi
    xchg rdi,[r12+DRAG_OFFER]
    call aui_offer_drop
    mov rdi,r12
    mov rsi,[rsp+128]
    call aui_offer_take
    mov rdi,rax
    call aui_offer_drop
    done
9:
#endif
    mov [r12+DRAG_ENTER_SERIAL],edx
    call .Lxy
    mov rdi,[r12+DRAG_OFFER]
    call aui_offer_drop
    mov rdi,r12
    mov rsi,[rsp+128]
    call aui_offer_take
    mov [r12+DRAG_OFFER],rax
    mov qword ptr [r12+DRAG_MASK],0
    mov dword ptr [r12+DRAG_ACTIVE],1
    mov r13,rax
    test rax,rax
    jz .Lreport
    mov ecx,[rax+8]
    xor ebx,ebx
    test ecx,3
    setnz bl
    and ecx,4
    shr ecx,1
    or ebx,ecx
    mov [r12+DRAG_MASK],ebx
    and ebx,[r12+DRAG_ACCEPT]
    cmp qword ptr [r12+DRAG_INFLIGHT],0
    je 1f
    xor ebx,ebx
1:  cmp ebx,3
    jne 2f
    mov ebx,2
2:  mov [r12+DRAG_FORMAT],ebx
    xor ebp,ebp
    test ebx,ebx
    jz .Laccept
    cmp dword ptr [r12+DATA_VER],3
    jb 3f
    mov dword ptr [rsp],1
    mov dword ptr [rsp+8],1
    mov rdi,[r13]
    req 4
3:  call .Lformat
    call aui_mime_name
    mov rbp,rax
.Laccept:
    mov eax,[r12+DRAG_ENTER_SERIAL]
    mov [rsp],eax
    mov [rsp+8],rbp
    mov rdi,[r13]
    req 0
.Lreport:
    mov rdi,r12
    mov esi,14
    call .Lhover
    done
.Lformat:
    mov edi,4
    cmp dword ptr [r12+DRAG_FORMAT],2
    je .Lret
    mov edi,1
    test dword ptr [r13+8],1
    jnz .Lret
    inc edi
.Lret:
    ret

internal aui_drag_motion
    cmp dword ptr [rdi+DRAG_ACTIVE],0
    je .Lret
    mov r9d,r8d
    mov r8d,ecx
    push rdi
    call .Lxy
    pop rdi
    mov esi,15
.Lhover:
    push rdi
    call aui_queue_event
    pop rdi
    mov rdx,[rdi+DRAG_POS]
    mov [rax+4],rdx
    mov edx,[rdi+DRAG_MASK]
    mov [rax+16],edx
    mov edx,[rdi+DRAG_FORMAT]
    mov [rax+12],edx
    mov edx,[rdi+DRAG_ENTER_SERIAL]
    mov [rax+28],edx
    ret

internal aui_drag_leave
    cmp dword ptr [rdi+DRAG_ACTIVE],0
    je .Lret
fn .Lleave
    mov dword ptr [r12+DRAG_ACTIVE],0
    mov esi,16
    call .Lhover
    xor edi,edi
    xchg rdi,[r12+DRAG_OFFER]
    call aui_offer_drop
    done

internal aui_drag_drop
fn .Ldrop
    mov dword ptr [r12+DRAG_ACTIVE],0
    xor r13d,r13d
    xchg r13,[r12+DRAG_OFFER]
    test r13,r13
    jz 4f
    cmp dword ptr [r12+DRAG_FORMAT],0
    je 3f
    mov [r12+DRAG_INFLIGHT],r13
    mov rax,[r12+DRAG_POS]
    mov [r12+DROP_POS],rax
    mov eax,[r12+DRAG_FORMAT]
    mov [r12+DROP_FORMAT],eax
    mov ebx,-6
    cmp dword ptr [r12+DATA_VER],3
    jb 1f
    cmp dword ptr [r13+16],1
    jne 2f
1:  call .Lformat
    mov edx,edi
    mov rdi,r12
    mov rsi,r13
    mov ecx,17
    call aui_offer_receive
    test eax,eax
    jg 4f
    mov ebx,eax
2:  mov rdi,r12
    mov esi,17
    mov edx,ebx
    xor ecx,ecx
    call aui_drag_received
    jmp 4f
3:  mov rdi,r13
    call aui_offer_drop
4:  done

internal aui_drag_received
fn .Lreceived
    mov ebx,edx
    mov rbp,rcx
    xor r13d,r13d
    xchg r13,[r12+DRAG_INFLIGHT]
    test r13,r13
    jz .Lorphan
    cmp ebx,1
    jne 1f
    cmp dword ptr [r12+DATA_VER],3
    jb 1f
    cmp dword ptr [r13+16],1
    jne .Lrejected
    mov rdi,[r13]
    req 3
    jmp 1f
.Lrejected:
    mov rdi,rbp
    call free@PLT
    xor ebp,ebp
    mov ebx,-6
1:  mov rdi,r13
    call aui_offer_drop
    mov rdi,r12
    mov esi,17
    mov rdx,rbp
    call aui_packet_push
    mov rdx,[r12+DROP_POS]
    mov [rax+4],rdx
    mov [rax+12],ebx
    mov edx,[r12+DROP_FORMAT]
    mov [rax+16],edx
    jmp 2f
.Lorphan:
    mov rdi,rbp
    call free@PLT
2:  done

internal aui_drag_dispose
fn .Ldispose
    mov rdi,[r12+DRAG_SRC]
    test rdi,rdi
    jz 1f
    call aui_drag_cancel
1:  mov rdi,r12
    call aui_drag_leave
    cmp qword ptr [r12+DRAG_INFLIGHT],0
    je 2f
    mov rdi,r12
    mov esi,17
    mov edx,-6
    xor ecx,ecx
    call aui_drag_received
2:  done
