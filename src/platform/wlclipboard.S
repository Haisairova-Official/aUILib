/* UTF-8 clipboard. A selection change never reads the user's clipboard.
 * The source snapshot remains live until replacement or cancellation. */
.intel_syntax noprefix
#include "../abi.inc"
#include "wlstate.inc"
#include "wlrequest.inc"
.text
internal aui_clip_selection
fn .Lselection
    mov rsi,rdx
    call aui_offer_take
    mov rbx,rax
    xchg [r12+CLIP_OFFER],rax
    mov rdi,rax
    call aui_offer_drop
#ifdef AUI_PLATFORM_WLGROUP
    /* selection may arrive BEFORE enter. Keep one offer per data device
     * but only announce it to the surface that owns keyboard focus. */
    cmp byte ptr [r12+WG_KEY],0
    je 1f
.Lannounce:
#endif
    mov rdi,r12
    mov esi,12
    call aui_queue_event
    test rbx,rbx
    jz 1f
    test dword ptr [rbx+8],3
    setnz byte ptr [rax+12]
1:  done

internal aui_clip_dispose
fn .Ldispose
    mov dword ptr [r12+CLIP_SERIAL],0
    cmp dword ptr [r12+CLIP_READING],0
    je 1f
    mov dword ptr [r12+CLIP_READING],0
    mov esi,13
    call aui_queue_event
    mov dword ptr [rax+12],-6
1:  xor edi,edi
    xchg rdi,[r12+CLIP_OFFER]
    call aui_offer_drop
    xor edi,edi
    xchg rdi,[r12+CLIP_SOURCE]
    call aui_source_drop
    done

begin_aui aui_clipboard_set
    xor eax,eax
    test rdi,rdi
    jz .Lend
    test edx,edx
    jz .Lend
    cmp edx,[rdi+CLIP_SERIAL]
    jne .Lend
    cmp qword ptr [rdi+DATA_DEVICE],0
    je .Lend
    mov r12,rdi
    mov ebx,edx
    xor r13d,r13d
    mov qword ptr [rsp],0
    test rsi,rsi
    jz .Lset
    mov edx,1
    call aui_source_make
    test rax,rax
    js .Lend
    mov r13,rax
    mov rax,[rax]
    mov [rsp],rax
.Lset:
    mov [rsp+8],ebx
    mov rdi,[r12+DATA_DEVICE]
    req 1
    xchg r13,[r12+CLIP_SOURCE]
    mov rdi,r13
    call aui_source_drop
    mov eax,1
.Lend:
    end_aui aui_clipboard_set

begin_aui aui_clipboard_request
    xor eax,eax
    test rdi,rdi
    jz 2f
#ifdef AUI_PLATFORM_WLGROUP
    cmp byte ptr [rdi+WG_KEY],0
    je 2f
#endif
    mov rsi,[rdi+CLIP_OFFER]
    test rsi,rsi
    jz 2f
    mov edx,[rsi+8]
    and edx,3
    jz 2f
    mov eax,-5
    cmp dword ptr [rdi+CLIP_READING],0
    jne 2f
    test edx,1
    jz 1f
    mov edx,1
1:  mov r12,rdi
    mov ecx,13
    call aui_offer_receive
    test eax,eax
    jle 2f
    mov dword ptr [r12+CLIP_READING],1
2:  end_aui aui_clipboard_request

#ifdef AUI_PLATFORM_WLGROUP
internal aui_clip_focus
    cmp qword ptr [rdi+CLIP_OFFER],0
    je .Lreturn
fn .Lfocused
    mov rbx,[r12+CLIP_OFFER]
    jmp .Lannounce
#endif
/* An outgoing source survives a leave. Sibling surfaces on one connection
 * can regain focus without another selection. Their cached incoming offer
 * stays inaccessible until enter, and is replaced on a new selection. */
internal aui_clip_blur
    mov dword ptr [rdi+CLIP_SERIAL],0
    cmp qword ptr [rdi+CLIP_OFFER],0
    je .Lreturn
#ifdef AUI_PLATFORM_WLGROUP
fn .Lretire
    mov rax,[r12+WG_PARENT]
    or rax,[r12+WG_CHILD]
    jz 1f
    cmp qword ptr [r12+KEYDEV],0
    jne 2f
1:  xor edi,edi
    xchg rdi,[r12+CLIP_OFFER]
    call aui_offer_drop
2:  xor ebx,ebx
    jmp .Lannounce
#else
    xor edx,edx
    jmp aui_clip_selection
#endif
.Lreturn:
    ret
#ifndef AUI_PLATFORM_WLKEYBOARD
/* Need only focus notifications. Do not load XKB for this profile. */
.section .data.rel.ro,"aw"
.balign 8
internal aui_clip_listener
#ifdef AUI_PLATFORM_WLGROUP
    .quad .LcloseMap,.LclipEnter,.LclipLeave,.Lreturn,.Lreturn
.text
.LclipEnter:
    cmp rcx,[rdi+SURF]
    sete byte ptr [rdi+WG_KEY]
    je aui_clip_focus
    ret
.LclipLeave:
    cmp rcx,[rdi+SURF]
    jne .Lreturn
    mov byte ptr [rdi+WG_KEY],0
    jmp aui_clip_blur
#else
    .quad .LcloseMap,.Lreturn,aui_clip_blur,.Lreturn,.Lreturn
#endif
.text
.LcloseMap:
    mov edi,ecx
    jmp close@PLT
#endif
