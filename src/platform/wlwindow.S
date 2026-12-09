/* Linux x86-64. Bind only versions with complete listener tables. */
.intel_syntax noprefix
#include "../abi.inc"
#include "wlwindow.inc"
#include "wlstate.inc"
#ifdef AUI_PLATFORM_WLDECORATION
.hidden aui_decoration_top_type
.globl aui_decoration_top_type
.set aui_decoration_top_type,.Lxdg_toplevel
#endif
.section .data.rel.ro,"aw"
.balign 8
.Lglobals: .quad wl_compositor_interface,wl_shm_interface,.Lxdg_wm_base,wl_seat_interface
    .quad .Lwp_viewporter,.Lwp_fractional_scale_manager_v1,.Lwp_cursor_shape_manager_v1
.Lregistry: .quad .Lglobal,.Lremove
.Lwm: .quad .Lping
.Lseat: .quad .Lcaps
#ifdef AUI_PLATFORM_WLREPEAT
    .quad .Lnoop
#endif
.Lxdg: .quad .Lconfigure
.Ltop: .quad .Lsize,.Lclose
.LscaleListener: .quad .Lscale
.Lbuffer: .quad .Lrelease
.Lpointer: .quad .Lenter,.Lleave,.Lmotion,.Lbutton,.Laxis
#ifdef AUI_PLATFORM_WLKEYBOARD
.hidden aui_key_listener
#endif
.section .rodata
.Lname: .asciz "aUILib"
.text
#include "wlrequest.inc"
#ifdef AUI_HAS_WAIT
#include "wlwait.inc"
#endif
/* A saturated queue loses intermediate input and explicitly resets focus. */
.hidden aui_queue_event
.globl aui_queue_event
aui_queue_event:
.Levent:
    mov eax,[rdi+TAIL]
    lea edx,[rax+1]
    and edx,127
    cmp edx,[rdi+HEAD]
    jne 1f
    mov [rdi+HEAD],eax
#ifdef AUI_PLATFORM_WLFRAME
    cmp byte ptr [rdi+FRAME_QUEUED],0
    je 8f
    mov byte ptr [rdi+FRAME_QUEUED],2
8:
#endif
    mov dword ptr [rdi+SERIAL],0
#ifdef AUI_PLATFORM_WLCLIPBOARD
    mov dword ptr [rdi+CLIP_SERIAL],0
#endif
#ifdef AUI_PLATFORM_WLREPEAT
    mov qword ptr [rdi+WAIT_BASE],0
#endif
#ifdef AUI_PLATFORM_WLPAYLOAD
    /* Existing callers also keep key/button parameters in volatile regs. */
    push rdi
    push rcx
    push r8
    push r9
    push rax
    call aui_packets_clear
    pop rax
    pop r9
    pop r8
    pop rcx
    pop rdi
    lea edx,[rax+1]
    and edx,127
#endif
    mov esi,10
1:  mov [rdi+TAIL],edx
    shl eax,5
    lea rax,[rdi+QUEUE+rax]
    pxor xmm0,xmm0
    movups [rax],xmm0
    movups [rax+16],xmm0
    mov [rax],esi
    mov rdx,[rdi+POS]
    mov [rax+4],rdx
    mov edx,[rdi+MODS]
    mov [rax+20],edx
    ret
fn .Lglobal
    mov r13d,edx
    mov r14,rcx
    mov r15,rsi
    mov [rsp+40],r8d
#ifdef AUI_PLATFORM_WAYLAND
    lea rdi,[r12+BLUR]
    call aui_wl_global
#endif
#ifdef AUI_PLATFORM_WLDATA
    mov rdi,r12
    mov esi,r13d
    mov rdx,r14
    mov ecx,[rsp+40]
    call aui_data_global
#endif
#ifdef AUI_PLATFORM_WLIME
    mov rdi,r12
    mov esi,r13d
    mov rdx,r14
    call aui_ime_global
#endif
#ifdef AUI_PLATFORM_WLPARENT
    mov rdi,r12
    mov esi,r13d
    mov rdx,r14
    call aui_parent_global
#endif
#ifdef AUI_PLATFORM_WLDECORATION
    mov rdi,r12
    mov esi,r13d
    mov rdx,r14
    call aui_dec_global
#endif
    lea rbp,[rip+.Lglobals]
    xor ebx,ebx
1:  mov rax,[rbp+rbx]
    mov rsi,[rax]
    mov rdi,r14
    call strcmp@PLT
    test eax,eax
    jz 2f
    add ebx,8
    cmp ebx,56
    jb 1b
    jmp 5f
2:  cmp ebx,SEAT-COMP
    jne .Lordinary
    mov rdi,r12
    mov esi,r13d
    mov edx,[rsp+40]
    call .LseatGlobal
    jmp 5f
.Lordinary:
    cmp qword ptr [r12+rbx+COMP],0
    jne 5f
    mov rdx,[rbp+rbx]
    mov rax,[rdx]
    mov [rsp],r13
    mov [rsp+8],rax
#ifdef AUI_PLATFORM_WLFRAME
    mov ecx,1
    test ebx,ebx
    jnz 8f
    cmp dword ptr [rsp+40],4
    jb 7f
    mov ecx,4
7:  mov [r12+FRAME_VER],ecx
8:  mov [rsp+16],rcx
    mov qword ptr [rsp+24],0
    mov rdi,r15
    req 0,1,0,ecx
#else
    mov qword ptr [rsp+16],1
    mov qword ptr [rsp+24],0
    mov rdi,r15
    req 0,1
#endif
    mov [r12+rbx+COMP],rax
    test rax,rax
    jz 5f
    cmp ebx,WM-COMP
    jne 3f
    listen .Lwm
    jmp 5f
3:
5:  done

fn .LseatGlobal
    cmp qword ptr [r12+SEAT],0
    je 1f
    cmp dword ptr [r12+SPARE_ID],0
    jne 9f
    mov [r12+SPARE_ID],esi
    mov [r12+SPARE_VERSION],edx
    jmp 9f
1:  mov [r12+SEAT_ID],esi
    mov [rsp],esi
    mov ebx,1
#ifdef AUI_PLATFORM_WLREPEAT
    mov ebx,4
    cmp edx,ebx
    cmovb ebx,edx
    mov [r12+SEAT_VERSION],ebx
#endif
    mov rdi,[r12+REG]
    mov rdx,[rip+wl_seat_interface@GOTPCREL]
    mov rax,[rdx]
    mov [rsp+8],rax
    mov [rsp+16],ebx
    mov qword ptr [rsp+24],0
    req 0,1,0,ebx
    mov [r12+SEAT],rax
    test rax,rax
    jz 9f
    listen .Lseat
#ifdef AUI_PLATFORM_WLDATA
    mov rdi,r12
    call aui_data_attach
#endif
#ifdef AUI_PLATFORM_WLIME
    mov rdi,r12
    call aui_ime_attach
#endif
9:  done

.macro forget off
    xor edi,edi
    xchg [r12+\off],rdi
    test rdi,rdi
    jz 8f
    .if \off == CUR
        req 0,0,1
    .else
#ifdef AUI_PLATFORM_WLREPEAT
        .if \off == KEYDEV || \off == PTRDEV
            cmp dword ptr [r12+SEAT_VERSION],3
            jb 7f
            .if \off == KEYDEV
                req 0,0,1
            .else
                req 1,0,1
            .endif
            jmp 8f
7:
        .endif
#endif
        call wl_proxy_destroy@PLT
    .endif
8:
.endm
fn .Lremove
    mov ebx,edx
#ifdef AUI_PLATFORM_WAYLAND
    lea rdi,[r12+BLUR]
    mov esi,edx
    call aui_wl_remove
#endif
#ifdef AUI_PLATFORM_WLDATA
    mov rdi,r12
    mov esi,ebx
    call aui_data_remove
#endif
#ifdef AUI_PLATFORM_WLIME
    mov rdi,r12
    mov esi,ebx
    call aui_ime_remove
#endif
#ifdef AUI_PLATFORM_WLPARENT
    mov rdi,r12
    mov esi,ebx
    call aui_parent_remove
#endif
#ifdef AUI_PLATFORM_WLDECORATION
    mov rdi,r12
    mov esi,ebx
    call aui_dec_remove
#endif
    cmp ebx,[r12+SPARE_ID]
    jne 1f
    mov dword ptr [r12+SPARE_ID],0
1:  cmp ebx,[r12+SEAT_ID]
    jne 9f
    mov dword ptr [r12+SEAT_ID],0
    mov rdi,r12
    xor edx,edx
    call .Lcaps
    forget SEAT
    mov rdi,r12
    mov esi,10
    call .Levent
    mov esi,[r12+SPARE_ID]
    test esi,esi
    jz 9f
    mov dword ptr [r12+SPARE_ID],0
    mov edx,[r12+SPARE_VERSION]
    mov rdi,r12
    call .LseatGlobal
9:  done
fn .Lping
    mov [rsp],edx
    mov rdi,rsi
    req 3
    done
.Lsize:
#ifdef AUI_PLATFORM_WLDECORATION
    jmp aui_dec_toplevel
#else
    test edx,edx
    jle 1f
    mov [rdi+WIDTH],edx
1:  test ecx,ecx
    jle .Lnoop
    mov [rdi+HEIGHT],ecx
#endif
.Lnoop:
    ret
.Lclose:
    mov dword ptr [rdi+CLOSED],1
    ret
fn .Lconfigure
    mov [rsp],edx
    mov rdi,rsi
    req 4
#ifdef AUI_PLATFORM_WLDECORATION
    mov eax,[r12+D_PENDING]
    mov [r12+D_APPLIED],eax
#endif
    mov dword ptr [r12+CONFIG],1
    mov rdi,r12
    mov esi,1
    call .Levent
    done
.Lscale:
    lea eax,[rdx-1]
    cmp eax,959
    ja .Lnoop
    mov [rdi+SCALE],edx
#ifdef AUI_PLATFORM_WLIME
    push rdi
    call aui_ime_rescale
    pop rdi
#endif
    cmp dword ptr [rdi+CONFIG],0
    je .Lnoop
    mov esi,1
    jmp .Levent
fn .Lcaps
    mov ebx,edx
    test bl,1
    jnz .LpointerCap
    mov dword ptr [r12+SERIAL],0
#ifdef AUI_PLATFORM_WLGROUP
    mov byte ptr [r12+WG_PTR],0
#endif
    forget CUR
    forget PTRDEV
    jmp 1f
.LpointerCap:
    cmp qword ptr [r12+PTRDEV],0
    jne 1f
    mov rdi,[r12+SEAT]
    mov qword ptr [rsp],0
    mov rdx,[rip+wl_pointer_interface@GOTPCREL]
#ifdef AUI_PLATFORM_WLREPEAT
    mov ebp,[r12+SEAT_VERSION]
    req 0,1,0,ebp
#else
    req 0,1
#endif
    test rax,rax
    jz 1f
    mov [r12+PTRDEV],rax
    listen .Lpointer
    cmp qword ptr [r12+CURM],0
    je 1f
    mov rax,[r12+PTRDEV]
    mov [rsp+8],rax
    construct CURM,1,.Lwp_cursor_shape_device_v1,CUR,1f
1:
#if defined(AUI_PLATFORM_WLKEYBOARD) || defined(AUI_PLATFORM_WLCLIPBOARD)
    test bl,2
    jnz .LkeyCap
    cmp qword ptr [r12+KEYDEV],0
    je 2f
    forget KEYDEV
#ifdef AUI_PLATFORM_WLGROUP
    mov byte ptr [r12+WG_KEY],0
#endif
#ifdef AUI_PLATFORM_WLCLIPBOARD
    mov rdi,r12
    call aui_clip_blur
#endif
#ifdef AUI_PLATFORM_WLKEYBOARD
    xor edi,edi
    xchg rdi,[r12+XKB]
    call xkb_state_unref@PLT
    mov dword ptr [r12+MODS],0
#ifdef AUI_PLATFORM_WLREPEAT
    mov qword ptr [r12+WAIT_BASE],0
    mov dword ptr [r12+R_RATE],0
#endif
    mov rdi,r12
    mov esi,7
    call .Levent
#endif
    jmp 2f
.LkeyCap:
    cmp qword ptr [r12+KEYDEV],0
    jne 2f
    mov rdi,[r12+SEAT]
    mov qword ptr [rsp],0
    mov rdx,[rip+wl_keyboard_interface@GOTPCREL]
#ifdef AUI_PLATFORM_WLREPEAT
    mov ebx,[r12+SEAT_VERSION]
    req 1,1,0,ebx
#else
    req 1,1
#endif
    test rax,rax
    jz 2f
    mov [r12+KEYDEV],rax
#ifdef AUI_PLATFORM_WLKEYBOARD
    listen aui_key_listener
#else
    listen aui_clip_listener
#endif
#endif
2:  done
#ifdef AUI_PLATFORM_WLGROUP
.Lenter:
    cmp rcx,[rdi+SURF]
    sete byte ptr [rdi+WG_PTR]
    jne .Lnoop
fn .Lgroup_enter_active
#else
fn .Lenter
#endif
    mov ebx,r8d
    mov ebp,r9d
    mov rdi,[r12+CUR]
    test rdi,rdi
    jz 1f
    mov [rsp],edx
    mov dword ptr [rsp+8],1
    req 1
1:  mov rdi,r12
    mov ecx,ebx
    mov r8d,ebp
    call .Lmotion
    done
.Lmotion:
#ifdef AUI_PLATFORM_WLGROUP
    cmp byte ptr [rdi+WG_PTR],0
    je .Lnoop
#endif
    movsxd rax,ecx
    mov ecx,[rdi+SCALE]
    imul rax,rcx
    cqo
    mov esi,30720
    idiv rsi
    mov [rdi+POS],eax
    movsxd rax,r8d
    imul rax,rcx
    cqo
    idiv rsi
    mov [rdi+POS+4],eax
    mov esi,3
    jmp .Levent
.Lleave:
#ifdef AUI_PLATFORM_WLGROUP
    cmp rcx,[rdi+SURF]
    jne .Lnoop
    mov byte ptr [rdi+WG_PTR],0
#endif
    mov dword ptr [rdi+SERIAL],0
    mov esi,8
    jmp .Levent
.Lbutton:
#ifdef AUI_PLATFORM_WLGROUP
    cmp byte ptr [rdi+WG_PTR],0
    je .Lnoop
#endif
    mov dword ptr [rdi+SERIAL],0
    test r9d,r9d
    jz 1f
    mov [rdi+SERIAL],edx
#ifdef AUI_PLATFORM_WLCLIPBOARD
    mov [rdi+CLIP_SERIAL],edx
#endif
1:  mov ecx,edx
    mov esi,4
    sub rsp,8
    call .Levent
    add rsp,8
    mov [rax+28],ecx
    mov [rax+16],r8d
    mov [rax+12],r9d
    ret
.Laxis:
#ifdef AUI_PLATFORM_WLGROUP
    cmp byte ptr [rdi+WG_PTR],0
    je .Lnoop
#endif
    mov esi,5
    sub rsp,8
    call .Levent
    add rsp,8
    mov [rax+16],ecx
    mov [rax+12],r8d
    ret
#ifdef AUI_PLATFORM_WLGROUP
.section .text.aui_window_create,"ax",@progbits
.globl aui_window_create
.type aui_window_create,@function
aui_window_create:
    xor r8d,r8d
    xor r9d,r9d
    jmp aui_group_create
.size aui_window_create,.-aui_window_create
.hidden aui_group_create
#define WIN_CREATE aui_group_create
#else
#define WIN_CREATE aui_window_create
#endif
begin_aui WIN_CREATE
#ifdef AUI_PLATFORM_WLGROUP
    mov [rsp+48],r8
    mov [rsp+56],r9
#endif
    mov r13,rdi
    mov r14,rsi
    lea eax,[rdx-1]
    cmp eax,16383
    ja .Lnull
    lea eax,[rcx-1]
    cmp eax,16383
    ja .Lnull
    mov ebx,edx
    mov ebp,ecx
    mov edi,1
    mov esi,WINDOW_BYTES
    call calloc@PLT
    test rax,rax
    jz .Lnull
    mov r12,rax
    mov [r12+WIDTH],ebx
    mov [r12+HEIGHT],ebp
    mov dword ptr [r12+SCALE],120
#ifdef AUI_PLATFORM_WLGROUP
    mov rdi,r12
    mov rsi,[rsp+48]
    mov rdx,[rsp+56]
    call aui_group_connect
#else
    xor edi,edi
    call wl_display_connect@PLT
#endif
    test rax,rax
    jz .Lfailed
    mov [r12],rax
    mov rdi,rax
    mov rdx,[rip+wl_registry_interface@GOTPCREL]
    mov qword ptr [rsp],0
    req 1,1
    test rax,rax
    jz .Lfailed
    mov [r12+REG],rax
    listen .Lregistry
    mov rdi,[r12]
    call wl_display_roundtrip@PLT
    test eax,eax
    js .Lfailed
    cmp qword ptr [r12+WM],0
    je .Lfailed
    cmp qword ptr [r12+SHM],0
    je .Lfailed
    mov rdi,[r12+COMP]
    test rdi,rdi
    jz .Lfailed
    mov rdx,[rip+wl_surface_interface@GOTPCREL]
    mov qword ptr [rsp],0
#ifdef AUI_PLATFORM_WLFRAME
    mov eax,[r12+FRAME_VER]
    req 0,1,0,eax
#else
    req 0,1
#endif
    test rax,rax
    jz .Lfailed
    mov [r12+SURF],rax
    mov [rsp+8],rax
    construct WM,2,.Lxdg_surface,XDG,.Lfailed
    listen .Lxdg
#ifdef AUI_PLATFORM_WLPOPUP
    mov rsi,[rsp+56]
    test rsi,rsi
    jz .Ltoplevel
    mov rdi,r12
    call aui_popup_setup
    test eax,eax
    jz .Lfailed
    jmp .Lrole_ready
.Ltoplevel:
#endif
    construct XDG,1,.Lxdg_toplevel,TOP,.Lfailed
    listen .Ltop
#ifdef AUI_PLATFORM_WLDECORATION
    mov rdi,r12
    call aui_dec_attach
    test eax,eax
    jz .Lfailed
#endif
#ifdef AUI_PLATFORM_WLGROUP
    mov rax,[rsp+48]
    test rax,rax
    jz .Ltitle
    mov rax,[rax+TOP]
    mov [rsp],rax
    mov rdi,[r12+TOP]
    req 1
.Ltitle:
#endif
    lea rax,[rip+.Lname]
    test r13,r13
    cmovz r13,rax
    test r14,r14
    cmovz r14,rax
    mov [rsp],r13
    mov rdi,[r12+TOP]
    req 2
    mov [rsp],r14
    mov rdi,[r12+TOP]
    req 3
.Lrole_ready:
    cmp qword ptr [r12+VP],0
    je 1f
    cmp qword ptr [r12+SCALEM],0
    je 1f
    mov rax,[r12+SURF]
    mov [rsp+8],rax
    construct VP,1,.Lwp_viewport,VIEW,.Lfailed
    construct SCALEM,1,.Lwp_fractional_scale_v1,FRAC,.Lfailed
    listen .LscaleListener
1:  mov rdi,[r12+SURF]
    req 6
    mov rdi,[r12]
    call wl_display_roundtrip@PLT
    test eax,eax
    js .Lfailed
    mov rax,r12
    jmp 2f
.Lfailed:
    mov rdi,r12
    call aui_window_destroy
.Lnull:
    xor eax,eax
2:  end_aui WIN_CREATE

begin_aui aui_window_poll
    mov r12,rdi
    mov r13,rsi
    mov ebp,edx
    test rdi,rdi
    jz .Llost
    test rsi,rsi
    jz .Llost
#ifdef AUI_PLATFORM_WLPAYLOAD
    xor edi,edi
    xchg rdi,[r12+CURRENT_PACKET]
    call free@PLT
#endif
    mov rdi,[r12]
    call wl_display_dispatch_pending@PLT
    test eax,eax
    js .Llost
#ifdef AUI_HAS_WAIT
    mov esi,ebp
    mov eax,[r12+HEAD]
    cmp eax,[r12+TAIL]
    jne 1f
    cmp dword ptr [r12+CLOSED],0
    je 2f
1:  xor esi,esi
2:  mov rdi,r12
    call aui_wait_once
    test eax,eax
    js .Llost
#endif
    xor ebx,ebx
.Lpop:
    cmp dword ptr [r12+CLOSED],0
    jne .Lclosing
    mov eax,[r12+HEAD]
    cmp eax,[r12+TAIL]
    jne .Ldeliver
#ifdef AUI_HAS_WAIT
    jmp .Ltimeout
#else
    test ebx,ebx
    jnz .Ltimeout
    inc ebx
    mov rdi,[r12]
    call wl_display_get_fd@PLT
    mov [rsp],eax
    mov dword ptr [rsp+4],1
.Lflush:
    mov rdi,[r12]
    call wl_display_flush@PLT
    test eax,eax
    jns 1f
    call __errno_location@PLT
    cmp dword ptr [rax],11
    jne .Llost
    or word ptr [rsp+4],4
1:  mov rdi,rsp
    mov esi,1
    mov edx,ebp
    call poll@PLT
    test eax,eax
    jz .Ltimeout
    js .Linterrupt
    test word ptr [rsp+6],1
    jnz 2f
    test word ptr [rsp+6],4
    jz .Llost
    mov rdi,[r12]
    call wl_display_flush@PLT
    jmp .Ltimeout
2:  mov rdi,[r12]
    call wl_display_dispatch@PLT
    test eax,eax
    js .Llost
    jmp .Lpop
#endif
.Lclosing:
    pxor xmm0,xmm0
    movups [r13],xmm0
    movups [r13+16],xmm0
    mov dword ptr [r13],2
    jmp .Lgot
.Ldeliver:
#ifdef AUI_PLATFORM_WLFRAME
    cmp byte ptr [r12+FRAME_QUEUED],2
    jne 8f
    pxor xmm0,xmm0
    movups [r13],xmm0
    movups [r13+16],xmm0
    mov dword ptr [r13],21
    mov eax,[r12+FRAME_TIME]
    mov [r13+16],eax
    jmp .LframeDelivered
8:
#endif
#ifdef AUI_PLATFORM_WLPAYLOAD
    xor edx,edx
    xchg rdx,[r12+PAYLOADS+rax*8]
    mov [r12+CURRENT_PACKET],rdx
#endif
    lea edx,[rax+1]
    and edx,127
    mov [r12+HEAD],edx
    shl eax,5
    movups xmm0,[r12+rax+QUEUE]
    movups xmm1,[r12+rax+QUEUE+16]
    movups [r13],xmm0
    movups [r13+16],xmm1
#ifdef AUI_PLATFORM_WLFRAME
    cmp dword ptr [r13],21
    jne .Lgot
.LframeDelivered:
    mov byte ptr [r12+FRAME_QUEUED],0
#endif
.Lgot:
    mov eax,1
    jmp .Lpolled
#ifndef AUI_HAS_WAIT
.Linterrupt:
    call __errno_location@PLT
    cmp dword ptr [rax],4
    jne .Llost
#endif
.Ltimeout:
    xor eax,eax
    jmp .Lpolled
.Llost:
    mov eax,-1
.Lpolled:
    end_aui aui_window_poll

/* Slot: proxy, mapping, length, busy, pixel width/height, padding, owner. */
.Lrelease:
    mov dword ptr [rdi+24],0
    mov rdi,[rdi+40]
    cmp dword ptr [rdi+WAITING],0
    je .Lnoop
    mov dword ptr [rdi+WAITING],0
    mov esi,9
    jmp .Levent
fn .LfreeSlot
    mov rdi,[r12]
    test rdi,rdi
    jz 1f
    req 0,0,1
    mov qword ptr [r12],0
1:  mov rdi,[r12+8]
    test rdi,rdi
    jz 2f
    mov rsi,[r12+16]
    call munmap@PLT
    mov qword ptr [r12+8],0
2:  done
.macro dimension offset,reg
    mov eax,[r12+\offset]
    dec eax
    cmp eax,16383
    ja .LbeginFail
    inc eax
    imul eax,[r12+SCALE]
    add eax,60
    xor edx,edx
    mov ecx,120
    div ecx
    lea edx,[rax-1]
    cmp edx,16383
    ja .LbeginFail
    mov \reg,eax
.endm
begin_aui aui_window_begin
    test rdi,rdi
    jz .LbeginFail
    test rsi,rsi
    jz .LbeginFail
    mov r12,rdi
    mov r13,rsi
    cmp qword ptr [r12+ACTIVE],0
    jne .LbeginFail
    cmp dword ptr [r12+CONFIG],0
    je .Lwait
#ifdef AUI_PLATFORM_WLDECORATION
    cmp qword ptr [r12+D_PROTO],0
    je 7f
    test dword ptr [r12+D_APPLIED],3
    jz .Lwait
7:
#endif
    lea r14,[r12+SLOTS]
#ifdef AUI_PLATFORM_WLFRAME
    cmp byte ptr [r12+FRAME_NEXT],0
    je 8f
    cmp dword ptr [r14+48+24],0
    jne 8f
    add r14,48
    jmp 1f
8:
#endif
    cmp dword ptr [r14+24],0
    je 1f
    add r14,48
    cmp dword ptr [r14+24],0
    je 1f
    mov dword ptr [r12+WAITING],1
.Lwait:
    xor eax,eax
    jmp .Lbegun
1:  dimension WIDTH,ebx
    dimension HEIGHT,ebp
    cmp qword ptr [r14],0
    je 2f
    cmp [r14+28],ebx
    jne 2f
    cmp [r14+32],ebp
    je .Lreuse
2:  mov rdi,r14
    call .LfreeSlot
    mov [r14+28],ebx
    mov [r14+32],ebp
    mov [r14+40],r12
    mov eax,ebx
    imul eax,ebp
    shl eax,2
    mov [r14+16],rax
    lea rdi,[rip+.Lname]
    mov esi,1
    call memfd_create@PLT
    test eax,eax
    js .LbeginFail
    mov r15d,eax
    mov edi,eax
    mov rsi,[r14+16]
    call ftruncate@PLT
    test eax,eax
    jnz .LfdFail
    xor edi,edi
    mov rsi,[r14+16]
    mov edx,3
    mov ecx,1
    mov r8d,r15d
    xor r9d,r9d
    call mmap@PLT
    cmp rax,-1
    je .LfdFail
    mov [r14+8],rax
    mov rdi,[r12+SHM]
    mov qword ptr [rsp],0
    mov [rsp+8],r15d
    mov rax,[r14+16]
    mov [rsp+16],rax
    mov rdx,[rip+wl_shm_pool_interface@GOTPCREL]
    req 0,1
    mov [rsp+56],rax
    mov edi,r15d
    call close@PLT
    mov rdi,[rsp+56]
    test rdi,rdi
    jz .LbeginFail
    mov qword ptr [rsp],0
    mov dword ptr [rsp+8],0
    mov [rsp+16],ebx
    mov [rsp+24],ebp
    lea eax,[rbx*4]
    mov [rsp+32],eax
    mov dword ptr [rsp+40],0
    mov rdx,[rip+wl_buffer_interface@GOTPCREL]
    req 0,1
    mov [r14],rax
    mov rdi,[rsp+56]
    req 1,0,1
    mov rax,[r14]
    test rax,rax
    jz .LbeginFail
    listen .Lbuffer,r14
.Lreuse:
    mov [r12+ACTIVE],r14
#ifdef AUI_PLATFORM_WLFRAME
    lea rax,[r12+SLOTS]
    cmp r14,rax
    sete [r12+FRAME_NEXT]
#endif
    mov rax,[r14+8]
    mov [r13],rax
    mov [r13+8],ebx
    mov [r13+12],ebp
    mov [r13+16],ebx
    mov eax,1
    jmp .Lbegun
.LfdFail:
    mov edi,r15d
    call close@PLT
.LbeginFail:
    mov eax,-1
.Lbegun:
    end_aui aui_window_begin
begin_aui aui_window_present
    mov r12,rdi
    test rdi,rdi
    jz .LbadPresent
    mov r13,[r12+ACTIVE]
    test r13,r13
    jz .LbadPresent
    mov qword ptr [r12+ACTIVE],0
    mov dword ptr [r13+24],1
    mov rdi,[r12+VIEW]
    test rdi,rdi
    jz 1f
    mov eax,[r12+WIDTH]
    mov [rsp],eax
    mov eax,[r12+HEIGHT]
    mov [rsp+8],eax
    req 2
1:
#ifdef AUI_PLATFORM_WAYLAND
    lea rdi,[r12+BLUR]
    mov rsi,[r12+COMP]
    mov rdx,[r12+SURF]
    mov ecx,[r12+WIDTH]
    mov r8d,[r12+HEIGHT]
    mov r9d,[r12+GLASS]
    call aui_wl_apply
#endif
    mov rdi,[r12+SURF]
    mov rax,[r13]
    mov [rsp],rax
    mov dword ptr [rsp+8],0
    mov dword ptr [rsp+16],0
    req 1
#ifdef AUI_PLATFORM_WLFRAME
    cmp byte ptr [r12+FRAME_SENT],0
    mov byte ptr [r12+FRAME_SENT],0
    jnz 8f
#endif
    mov rdi,[r12+SURF]
    mov dword ptr [rsp],0
    mov eax,[r12+WIDTH]
    mov [rsp+16],eax
    mov eax,[r12+HEIGHT]
    mov [rsp+24],eax
    req 2
#ifdef AUI_PLATFORM_WLFRAME
8:
#endif
    mov rdi,[r12+SURF]
    req 6
    mov rdi,[r12]
    call wl_display_flush@PLT
    test eax,eax
    jns 2f
    call __errno_location@PLT
    cmp dword ptr [rax],11
    jne .LbadPresent
2:
#ifdef AUI_PLATFORM_WLGROUP
    mov byte ptr [r12+WG_MAPPED],1
#endif
    mov eax,1
    jmp 3f
.LbadPresent:
    xor eax,eax
3:  end_aui aui_window_present
begin_aui aui_window_action
    mov r12,rdi
    test rdi,rdi
    jz .Lreject
#ifdef AUI_PLATFORM_WLPOPUP
    cmp byte ptr [r12+WG_POPUP],0
    jne .Lreject
#endif
    mov rdi,[r12+TOP]
    cmp esi,6
    jne 1f
#ifdef AUI_PLATFORM_WAYLAND
    mov [r12+GLASS],edx
    jmp .Laccept
#else
    jmp .Lreject
#endif
1:  cmp esi,4
    jb 2f
    cmp esi,5
    ja .Lreject
    mov rax,[r12+SEAT]
    test rax,rax
    jz .Lreject
    mov [rsp],rax
    mov eax,[r12+SERIAL]
    test eax,eax
    jz .Lreject
    mov [rsp+8],eax
    cmp esi,4
    jne 3f
    req 5
    jmp .Laccept
3:  cmp edx,10
    ja .Lreject
    mov eax,0x776
    bt eax,edx
    jnc .Lreject
    mov [rsp+16],edx
    req 6
    jmp .Laccept
2:  cmp esi,1
    jb .Lreject
    jne 4f
    req 13
    jmp .Laccept
4:  cmp esi,2
    jne 5f
    req 9
    jmp .Laccept
5:  req 10
.Laccept:
    mov eax,1
    jmp 6f
.Lreject:
    xor eax,eax
6:  end_aui aui_window_action
begin_aui aui_window_scale
    xor eax,eax
    test rdi,rdi
    jz 1f
    mov eax,[rdi+SCALE]
1:  end_aui aui_window_scale
begin_aui aui_window_destroy
    test rdi,rdi
    jz 4f
    mov r12,rdi
#ifdef AUI_PLATFORM_WLFRAME
    xor edi,edi
    xchg rdi,[r12+FRAME_CB]
    test rdi,rdi
    jz 8f
    call wl_proxy_destroy@PLT
8:  mov rdi,r12
#endif
#ifdef AUI_PLATFORM_WLGROUP
    call aui_group_retire
    test eax,eax
    jz 4f
    mov rdi,r12
#endif
#ifdef AUI_PLATFORM_WLPARENT
    mov rdi,r12
    call aui_parent_dispose
    mov rdi,r12
#endif
#ifdef AUI_PLATFORM_WLDECORATION
    mov rdi,r12
    call aui_dec_dispose
    mov rdi,r12
#endif
#ifdef AUI_PLATFORM_WLDATA
    mov rdi,r12
    call aui_data_dispose
    mov rdi,r12
#endif
#ifdef AUI_PLATFORM_WLIME
    call aui_ime_dispose
    mov rdi,r12
#endif
#ifdef AUI_PLATFORM_WLPAYLOAD
    call aui_packets_clear
    mov rdi,[r12+CURRENT_PACKET]
    call free@PLT
#endif
    lea rdi,[r12+SLOTS]
    call .LfreeSlot
    lea rdi,[r12+SLOTS+48]
    call .LfreeSlot
#ifdef AUI_PLATFORM_WAYLAND
    lea rdi,[r12+BLUR]
    call aui_wl_dispose
#endif
#ifdef AUI_PLATFORM_WLKEYBOARD
    mov rdi,[r12+XKB]
    call xkb_state_unref@PLT
#endif
    mov ebx,CUR
1:  mov rdi,[r12+rbx]
    test rdi,rdi
    jz 2f
#ifdef AUI_PLATFORM_WLGROUP
    mov esi,ebx
    mov rdx,r12
    call aui_group_drop
#else
    call wl_proxy_destroy@PLT
#endif
2:  sub ebx,8
    jnz 1b
#ifdef AUI_PLATFORM_WLGROUP
    mov rdi,r12
    call aui_group_release
#else
    mov rdi,[r12]
    test rdi,rdi
    jz 3f
    call wl_display_disconnect@PLT
#endif
3:  mov rdi,r12
    call free@PLT
4:  end_aui aui_window_destroy
