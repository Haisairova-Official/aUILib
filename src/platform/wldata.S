/* wl_data_device v1..3, shared only by requested data features.
 * Offer record: proxy, MIME mask, actions, preferred action, padding, owner.
 * Source record: proxy, owner, length, MIME, copied NUL-terminated bytes.
 * Every proxy has its own listener data. Protocol fds have one owner. */
.intel_syntax noprefix
#include "../abi.inc"
#include "wlstate.inc"
#include "wlrequest.inc"
.section .rodata
.Lutf: .asciz "text/plain;charset=utf-8"
.Lplain: .asciz "text/plain"
#ifdef AUI_PLATFORM_WLDND
.Luri: .asciz "text/uri-list"
#endif
.section .data.rel.ro,"aw"
.balign 8
.Ldevice:
    .quad .Loffer
#ifdef AUI_PLATFORM_WLDND
    .quad aui_drag_enter,aui_drag_leave,aui_drag_motion,aui_drag_drop
#else
    .quad .LignoreEnter,.Lnoop,.Lnoop,.Lnoop
#endif
#ifdef AUI_PLATFORM_WLCLIPBOARD
    .quad aui_clip_selection
#else
    .quad .LignoreSelection
#endif
.LofferListener:
    .quad .Lmime
#ifdef AUI_PLATFORM_WLDND
    .quad .Lactions,.Laction
#else
    .quad .Lnoop,.Lnoop
#endif
.LsourceListener:
    .quad .Lnoop,.Lsend,.Lcancel
#ifdef AUI_PLATFORM_WLDND
    .quad aui_drag_performed,aui_drag_finished,aui_drag_action
#else
    .quad .Lnoop,.Lnoop,.Lnoop
#endif
.text
internal aui_data_global
    cmp qword ptr [rdi+DATA_MANAGER],0
    jne .Lnoop
    cmp byte ptr [rdx],'w'
    jne .Lnoop
fn .Lbind
    mov ebx,esi
    mov ebp,ecx
    mov rdi,rdx
    mov rax,[rip+wl_data_device_manager_interface@GOTPCREL]
    mov rsi,[rax]
    call strcmp@PLT
    test eax,eax
    jnz 1f
    mov eax,3
    cmp ebp,eax
    cmova ebp,eax
    mov rdi,[r12+REG]
    mov rdx,[rip+wl_data_device_manager_interface@GOTPCREL]
    mov rax,[rdx]
    mov [rsp],ebx
    mov [rsp+8],rax
    mov [rsp+16],ebp
    mov qword ptr [rsp+24],0
    req 0,1,0,ebp
    mov [r12+DATA_MANAGER],rax
    mov [r12+DATA_ID],ebx
    mov [r12+DATA_VER],ebp
    mov rdi,r12
    call aui_data_attach
1:  done

internal aui_data_attach
    cmp qword ptr [rdi+DATA_DEVICE],0
    jne .Lnoop
    cmp qword ptr [rdi+DATA_MANAGER],0
    je .Lnoop
    mov rax,[rdi+SEAT]
    test rax,rax
    jz .Lnoop
fn .Lattach
    mov [rsp+8],rax
    mov qword ptr [rsp],0
    mov rdi,[r12+DATA_MANAGER]
    mov rdx,[rip+wl_data_device_interface@GOTPCREL]
    mov ebx,[r12+DATA_VER]
    req 1,1,0,ebx
    mov [r12+DATA_DEVICE],rax
    test rax,rax
    jz 1f
    listen .Ldevice
1:  done
.Lnoop:
    ret

internal aui_data_remove
    cmp esi,[rdi+DATA_ID]
    je aui_data_dispose
    cmp esi,[rdi+SEAT_ID]
    jne .Lnoop
    xor esi,esi
    jmp .Ldispose
internal aui_data_dispose
    mov esi,1
fn .Ldispose
    mov ebx,esi
    call aui_io_dispose
    mov rdi,[r12+DATA_PENDING]
    mov qword ptr [r12+DATA_PENDING],0
    call aui_offer_drop
#ifdef AUI_PLATFORM_WLCLIPBOARD
    mov rdi,r12
    call aui_clip_dispose
#endif
#ifdef AUI_PLATFORM_WLDND
    mov rdi,r12
    call aui_drag_dispose
#endif
    xor edi,edi
    xchg rdi,[r12+DATA_DEVICE]
    test rdi,rdi
    jz 2f
    cmp dword ptr [r12+DATA_VER],2
    jb 1f
    req 2,0,1
    jmp 2f
1:  call wl_proxy_destroy@PLT
2:  test ebx,ebx
    jz 3f
    mov dword ptr [r12+DATA_ID],0
    xor edi,edi
    xchg rdi,[r12+DATA_MANAGER]
    test rdi,rdi
    jz 3f
    call wl_proxy_destroy@PLT
3:  done

fn .Loffer
    mov rbx,rdx
    mov rdi,[r12+DATA_PENDING]
    call aui_offer_drop
    mov edi,1
    mov esi,32
    call calloc@PLT
    mov [r12+DATA_PENDING],rax
    test rax,rax
    jz 1f
    mov [rax],rbx
    mov [rax+24],r12
    mov r13,rax
    mov rax,rbx
    listen .LofferListener,r13
    jmp 2f
1:  mov rdi,rbx
    req 2,0,1
2:  done

/* Transfer the pending offer to a selection or a drag, never both. */
internal aui_offer_take
    xor eax,eax
    cmp rsi,0
    je .Lnoop
    mov rdx,[rdi+DATA_PENDING]
    test rdx,rdx
    jz .Lnoop
    cmp [rdx],rsi
    jne .Lnoop
    xchg rax,[rdi+DATA_PENDING]
    ret
#ifndef AUI_PLATFORM_WLDND
.LignoreEnter:
    mov rsi,[rsp+8]
    jmp .Lignore
#endif
#ifndef AUI_PLATFORM_WLCLIPBOARD
.LignoreSelection:
    mov rsi,rdx
#endif
.Lignore:
    sub rsp,8
    call aui_offer_take
    add rsp,8
    mov rdi,rax
internal aui_offer_drop
    test rdi,rdi
    jz .Lnoop
fn .LfreeOffer
    mov rdi,[r12]
    req 2,0,1
    mov rdi,r12
    call free@PLT
    done

/* 1 canonical UTF-8, 2 plain, 4 URI list. */
internal aui_mime_name
    lea rax,[rip+.Lutf]
    cmp edi,1
    je .Lnoop
#ifdef AUI_PLATFORM_WLDND
    lea rax,[rip+.Luri]
    cmp edi,4
    je .Lnoop
#endif
    lea rax,[rip+.Lplain]
    ret
fn .Lmime
    mov r13,rdx
    mov ebx,1
1:  mov edi,ebx
    call aui_mime_name
    mov rdi,r13
    mov rsi,rax
    call strcmp@PLT
    test eax,eax
    jz 2f
    add ebx,ebx
#ifdef AUI_PLATFORM_WLDND
    cmp ebx,4
#else
    cmp ebx,2
#endif
    jbe 1b
    jmp 3f
2:  or [r12+8],ebx
3:  done
#ifdef AUI_PLATFORM_WLDND
.Lactions:
    mov [rdi+12],edx
    ret
.Laction:
    mov [rdi+16],edx
    ret
#endif

/* (window,offer,format,event) -> 1 queued or negative error. */
internal aui_offer_receive
fn .Lreceive
    mov r13,rsi
    mov ebx,edx
    mov ebp,ecx
    lea rdi,[rsp+40]
    mov esi,0x80000
    call pipe2@PLT
    test eax,eax
    js 2f
    mov rdi,r12
    mov esi,[rsp+40]
    mov edx,ebp
    call aui_io_read
    mov r14d,eax
    test eax,eax
    js 1f
    mov edi,ebx
    call aui_mime_name
    mov [rsp],rax
    mov eax,[rsp+44]
    mov [rsp+8],eax
    mov rdi,[r13]
    req 1
    mov r14d,1
1:  mov edi,[rsp+44]
    call close@PLT
    mov eax,r14d
    jmp 3f
2:  mov eax,-2
3:  done

/* (window,text,mime) -> source pointer or sign-extended error. */
internal aui_source_make
fn .Lsource
    mov r13,rsi
    mov ebp,edx
    mov rdi,rsi
    call aui_utf8_length
    test eax,eax
    js .Linvalid
    cmp eax,1048576
    ja .Llarge
    mov ebx,eax
    lea edi,[rbx+25]
    call malloc@PLT
    test rax,rax
    jz .Lerror
    mov r14,rax
    mov [r14+8],r12
    mov [r14+16],ebx
    mov [r14+20],ebp
    lea rdi,[r14+24]
    mov rsi,r13
    lea ecx,[rbx+1]
    rep movsb
    mov rdi,[r12+DATA_MANAGER]
    mov qword ptr [rsp],0
    mov rdx,[rip+wl_data_source_interface@GOTPCREL]
    mov ebx,[r12+DATA_VER]
    req 0,1,0,ebx
    test rax,rax
    jz .LfailedSource
    mov [r14],rax
    listen .LsourceListener,r14
    mov edi,ebp
    call aui_mime_name
    mov [rsp],rax
    mov rdi,[r14]
    req 0
    cmp ebp,1
    jne 1f
    lea rax,[rip+.Lplain]
    mov [rsp],rax
    mov rdi,[r14]
    req 0
1:  mov rax,r14
    jmp 2f
.LfailedSource:
    mov rdi,r14
    call free@PLT
.Lerror:
    mov rax,-2
    jmp 2f
.Linvalid:
    mov rax,-1
    jmp 2f
.Llarge:
    mov rax,-3
2:  done

fn .Lsend
    mov r13,rdx
    mov ebx,ecx
    mov edi,[r12+20]
    call aui_mime_name
    mov rdi,r13
    mov rsi,rax
    call strcmp@PLT
    test eax,eax
    jz 1f
    cmp dword ptr [r12+20],1
    jne 2f
    mov rdi,r13
    lea rsi,[rip+.Lplain]
    call strcmp@PLT
    test eax,eax
    jnz 2f
1:  mov rdi,[r12+8]
    mov esi,ebx
    lea rdx,[r12+24]
    mov ecx,[r12+16]
    call aui_io_send
    test eax,eax
    jns 3f
    mov esi,eax
    mov rdi,[r12+8]
    call aui_data_sent
    jmp 3f
2:  mov edi,ebx
    call close@PLT
3:  done
.Lcancel:
    mov rax,[rdi+8]
#ifdef AUI_PLATFORM_WLCLIPBOARD
    cmp [rax+CLIP_SOURCE],rdi
    jne 1f
    mov qword ptr [rax+CLIP_SOURCE],0
    jmp aui_source_drop
1:
#endif
#ifdef AUI_PLATFORM_WLDND
    jmp aui_drag_cancel
#endif
internal aui_source_drop
    test rdi,rdi
    jz .Lnoop
fn .LfreeSource
    mov rdi,[r12]
    req 1,0,1
    mov rdi,r12
    call free@PLT
    done

internal aui_data_sent
    push rsi
    mov esi,20
    call aui_queue_event
    pop rdx
    mov [rax+12],edx
    ret
internal aui_data_received
#ifdef AUI_PLATFORM_WLCLIPBOARD
    cmp esi,13
    jne 1f
    mov dword ptr [rdi+CLIP_READING],0
    push rdx
    mov rdx,rcx
    call aui_packet_push
    pop rdx
    mov [rax+12],edx
    ret
1:
#endif
#ifdef AUI_PLATFORM_WLDND
    jmp aui_drag_received
#else
    mov rdi,rcx
    jmp free@PLT
#endif
#include "wltransfer.inc"
