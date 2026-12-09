/* Linux x86-64. text-input-v3 v1. The compositor owns the candidate UI.
 * Pending strings are copied at callback time and published together on done. */
.intel_syntax noprefix
#include "../abi.inc"
#include "wlstate.inc"
#include "wlrequest.inc"
#include "wlime.inc"
.equ MANAGER,IME
.equ INPUT,IME+8
.equ MANAGER_ID,IME+16
.equ ENTERED,IME+20
.equ ENABLED,IME+24
.equ COUNT,IME+28
.equ HOLD,IME+32
.equ DIRTY,IME+36
.equ STATE,IME+40
.equ FIELD,STATE+32
.equ FLAGS,STATE+36
.equ COMMIT,IME+80
.equ PREEDIT,IME+88
.equ CUR_BEGIN,IME+96
.equ CUR_END,IME+100
.equ DELETE,IME+104
.equ MIN_SERIAL,IME+112
.equ INVALID_BATCH,IME+116
.section .data.rel.ro,"aw"
.balign 8
#ifdef AUI_PLATFORM_WLGROUP
.Llistener: .quad .Lenter,.LsurfaceLeave,.Lpreedit,.Lcommit,.Ldelete,.Ldone
#else
.Llistener: .quad .Lenter,.Lleave,.Lpreedit,.Lcommit,.Ldelete,.Ldone
#endif
.text
internal aui_ime_global
    cmp qword ptr [rdi+MANAGER],0
    jne .Lret
    mov rax,[rip+.Lzwp_text_input_manager_v3]
    cmp byte ptr [rdx],'z'
    jne .Lret
    push r12
    push rbx
    sub rsp,40
    mov r12,rdi
    mov ebx,esi
    mov rdi,rdx
    mov rsi,rax
    call strcmp@PLT
    test eax,eax
    jnz 1f
    mov rdi,[r12+REG]
    lea rdx,[rip+.Lzwp_text_input_manager_v3]
    mov rax,[rdx]
    mov [rsp],ebx
    mov [rsp+8],rax
    mov qword ptr [rsp+16],1
    mov qword ptr [rsp+24],0
    req 0,1
    mov [r12+MANAGER],rax
    mov [r12+MANAGER_ID],ebx
    mov rdi,r12
    call aui_ime_attach
1:  add rsp,40
    pop rbx
    pop r12
.Lret: ret

internal aui_ime_attach
    cmp qword ptr [rdi+MANAGER],0
    je .Lret
    cmp qword ptr [rdi+INPUT],0
    jne .Lret
    mov rax,[rdi+SEAT]
    test rax,rax
    jz .Lret
    push r12
    sub rsp,16
    mov r12,rdi
    mov [rsp+8],rax
    construct MANAGER,1,.Lzwp_text_input_v3,INPUT,1f
    listen .Llistener
1:  add rsp,16
    pop r12
    ret

/* Clear only the double-buffered state. */
fn .Ldiscard
    mov dword ptr [r12+INVALID_BATCH],0
    xor edi,edi
    xchg rdi,[r12+COMMIT]
    call free@PLT
    xor edi,edi
    xchg rdi,[r12+PREEDIT]
    call free@PLT
    mov qword ptr [r12+CUR_BEGIN],0
    mov qword ptr [r12+DELETE],0
    done

internal aui_ime_remove
    cmp esi,[rdi+MANAGER_ID]
    je .LdropManager
    cmp esi,[rdi+SEAT_ID]
    jne .Lret
    xor esi,esi
    jmp .Ldrop
.LdropManager:
    mov esi,1
    jmp .Ldrop
internal aui_ime_dispose
    mov esi,2
fn .Ldrop
    mov ebx,esi
    cmp esi,2
    je 1f
    call .Lleave
    jmp 2f
1:  call .Ldiscard
2:  /* Losing a seat/manager ends the session. Never replay a previous
     * field into a newly created text-input proxy. */
    mov dword ptr [r12+FIELD],0
    xor edi,edi
    xchg rdi,[r12+STATE]
    call free@PLT
    xor edi,edi
    xchg rdi,[r12+INPUT]
    test rdi,rdi
    jz 3f
    req 0,0,1
3:  mov dword ptr [r12+COUNT],0
    mov dword ptr [r12+MIN_SERIAL],0
    test ebx,ebx
    jz 4f
    mov dword ptr [r12+MANAGER_ID],0
    xor edi,edi
    xchg rdi,[r12+MANAGER]
    test rdi,rdi
    jz 4f
    req 0,0,1
4:  done

.Lenter:
    cmp rdx,[rdi+SURF]
    jne .Lret
    mov dword ptr [rdi+ENTERED],1
    jmp aui_ime_rescale
#ifdef AUI_PLATFORM_WLGROUP
.LsurfaceLeave:
    cmp rdx,[rdi+SURF]
    jne .Lret
#endif
.Lleave:
    mov dword ptr [rdi+ENTERED],0
    xor esi,esi
    jmp .Ldisable
fn .Ldisable
    mov ebx,esi
    mov qword ptr [r12+HOLD],0
    call .Ldiscard
    cmp dword ptr [r12+ENABLED],0
    je 1f
    mov dword ptr [r12+ENABLED],0
    mov rdi,r12
    mov esi,[r12+COUNT]
    call .Lpublish
    test ebx,ebx
    jz 2f
    mov rdi,[r12+INPUT]
    req 2
    mov rdi,[r12+INPUT]
    req 7
    inc dword ptr [r12+COUNT]
2:  mov eax,[r12+COUNT]
    inc eax
    mov [r12+MIN_SERIAL],eax
1:  done

/* Keep a bounded UTF-8 window around both selection endpoints. No bytes
 * from a password field are retained or sent. */
begin_aui aui_ime_focus
    test rdi,rdi
    jz .Lbad
    mov r12,rdi
    mov r13,rsi
    cmp qword ptr [r12+INPUT],0
    je .Lmissing
    test rsi,rsi
    jz .Loff
    cmp dword ptr [r13+32],0
    jle .Lbad
    cmp dword ptr [r13+36],3
    ja .Lbad
    cmp dword ptr [r13+24],0
    jl .Lbad
    cmp dword ptr [r13+28],0
    jl .Lbad
    mov r14,[r13]
    test r14,r14
    jz .Lbad
    mov rdi,r14
    call aui_utf8_length
    test eax,eax
    js .Lbad
    mov ebp,eax
    mov ebx,[r13+8]
    mov r15d,[r13+12]
    cmp ebx,eax
    ja .Lbad
    cmp r15d,eax
    ja .Lbad
    mov al,[r14+rbx]
    and al,0xc0
    cmp al,0x80
    je .Lbad
    mov al,[r14+r15]
    and al,0xc0
    cmp al,0x80
    je .Lbad
    movups xmm0,[r13]
    movups xmm1,[r13+16]
    mov rax,[r13+32]
    movups [rsp],xmm0
    movups [rsp+16],xmm1
    mov [rsp+32],rax
    mov qword ptr [rsp],0
    test dword ptr [r13+36],1
    jnz .Lsave
    cmp ebx,r15d
    jbe 1f
    xchg ebx,r15d
1:  mov eax,r15d
    sub eax,ebx
    cmp eax,4000
    ja .Lsave
    mov ecx,4000
    sub ecx,eax
    shr ecx,1
    sub ebx,ecx
    jns 2f
    xor ebx,ebx
2:  lea eax,[rbx+4000]
    cmp eax,ebp
    jbe 3f
    mov eax,ebp
    lea ebx,[rax-4000]
    test ebx,ebx
    jns 3f
    xor ebx,ebx
3:  mov dl,[r14+rbx]
    and dl,0xc0
    cmp dl,0x80
    jne 4f
    inc ebx
    jmp 3b
4:  mov dl,[r14+rax]
    and dl,0xc0
    cmp dl,0x80
    jne 5f
    dec eax
    jmp 4b
5:  sub [rsp+8],ebx
    sub [rsp+12],ebx
    sub eax,ebx
    mov esi,eax
    lea rdi,[r14+rbx]
    call strndup@PLT
    test rax,rax
    jz .Lbad
    mov [rsp],rax
.Lsave:
    mov eax,[rsp+32]
    cmp eax,[r12+FIELD]
    jne .Lswitch
    mov eax,[rsp+36]
    xor eax,[r12+FLAGS]
    test eax,1
    jnz .Lswitch
    mov rax,[rsp]
    test rax,rax
    setz cl
    cmp qword ptr [r12+STATE],0
    setz dl
    cmp cl,dl
    je .Lcopy
.Lswitch:
    mov rdi,r12
    mov esi,1
    call .Ldisable
.Lcopy:
    mov rdi,[r12+STATE]
    call free@PLT
    movups xmm0,[rsp]
    movups xmm1,[rsp+16]
    mov rax,[rsp+32]
    movups [r12+STATE],xmm0
    movups [r12+STATE+16],xmm1
    mov [r12+STATE+32],rax
    mov rdi,r12
    call aui_ime_rescale
    jmp .Lsuccess
.Loff:
    mov esi,1
    call .Ldisable
    mov rdi,[r12+STATE]
    call free@PLT
    mov qword ptr [r12+STATE],0
    mov dword ptr [r12+FIELD],0
.Lsuccess:
    mov eax,1
    jmp .Lreturn
.Lmissing:
    xor eax,eax
    jmp .Lreturn
.Lbad:
    mov eax,-1
.Lreturn:
    end_aui aui_ime_focus

internal aui_ime_rescale
    cmp dword ptr [rdi+ENTERED],0
    je .Lret
    cmp dword ptr [rdi+FIELD],0
    je .Lret
    mov dword ptr [rdi+DIRTY],1
    cmp dword ptr [rdi+HOLD],0
    jne .Lret
fn .Lsend
    mov dword ptr [r12+DIRTY],0
    cmp dword ptr [r12+ENABLED],0
    jne 1f
    mov dword ptr [r12+ENABLED],1
    mov rdi,[r12+INPUT]
    req 1
1:  test dword ptr [r12+FLAGS],2
    jz 8f
    and dword ptr [r12+FLAGS],-3
    mov dword ptr [rsp],1
    mov rdi,[r12+INPUT]
    req 4
8:  mov rax,[r12+STATE]
    test rax,rax
    jz 2f
    mov [rsp],rax
    mov eax,[r12+STATE+8]
    mov [rsp+8],eax
    mov eax,[r12+STATE+12]
    mov [rsp+16],eax
    mov rdi,[r12+INPUT]
    req 3
2:  xor eax,eax
    xor edx,edx
    cmp dword ptr [r12+FLAGS],0
    je 3f
    mov eax,192
    mov edx,8
3:  mov [rsp],eax
    mov [rsp+8],edx
    mov rdi,[r12+INPUT]
    req 5
    xor ebx,ebx
    mov ecx,[r12+SCALE]
4:  movsxd rax,dword ptr [r12+STATE+16+rbx*4]
    imul rax,rax,120
    cqo
    idiv rcx
    cmp ebx,2
    jb 5f
    test eax,eax
    jnz 5f
    inc eax
5:  mov [rsp+rbx*8],eax
    inc ebx
    cmp ebx,4
    jb 4b
    mov rdi,[r12+INPUT]
    req 6
    mov rdi,[r12+INPUT]
    req 7
    inc dword ptr [r12+COUNT]
    done

.Lpreedit:
    mov [rdi+CUR_BEGIN],ecx
    mov [rdi+CUR_END],r8d
    lea rsi,[rdi+PREEDIT]
    jmp .Lstring
.Lcommit:
    lea rsi,[rdi+COMMIT]
fn .Lstring
    mov rbx,rsi
    mov r13,rdx
    xor edi,edi
    xchg [rbx],rdi
    call free@PLT
    test r13,r13
    jz 1f
    mov rdi,r13
    call aui_utf8_length
    cmp eax,4000
    ja .LstringFail
    mov rdi,r13
    call strdup@PLT
    test rax,rax
    jz .LstringFail
    mov [rbx],rax
    jmp 1f
.LstringFail:
    mov dword ptr [r12+INVALID_BATCH],1
1:  done
.Ldelete:
    mov [rdi+DELETE],edx
    mov [rdi+DELETE+4],ecx
    ret
fn .Ldone
    mov ebx,edx
    cmp dword ptr [r12+ENABLED],0
    je .Lclear
    mov eax,ebx
    sub eax,[r12+MIN_SERIAL]
    js .Lclear
    xor eax,eax
    cmp ebx,[r12+COUNT]
    setne al
    mov [r12+HOLD],eax
    cmp dword ptr [r12+INVALID_BATCH],0
    jne .LfailedBatch
    mov esi,ebx
    call .Lpublish
    jmp .Lclear
.LfailedBatch:
    mov esi,10
    call aui_queue_event
.Lclear:
    mov rdi,r12
    call .Ldiscard
    cmp dword ptr [r12+DIRTY],0
    je 1f
    mov rdi,r12
    call aui_ime_rescale
1:  done

/* Form one contiguous AuiImeBatch plus both terminated strings. */
fn .Lpublish
    mov ebx,esi
    xor r13d,r13d
    xor r14d,r14d
    mov rdi,[r12+COMMIT]
    test rdi,rdi
    jz 1f
    call strlen@PLT
    mov r13d,eax
1:  mov rdi,[r12+PREEDIT]
    test rdi,rdi
    jz 2f
    call strlen@PLT
    mov r14d,eax
2:
#ifdef AUI_PLATFORM_WLREPEAT
    mov [r12+R_COMPOSING],r14d
    test r14d,r14d
    jz 7f
    mov qword ptr [r12+WAIT_BASE],0
7:
#endif
    lea ebp,[r13+r14+34]
    lea edi,[rbp+8]
    mov esi,1
    call calloc@PLT
    test rax,rax
    jz 5f
    mov r15,rax
    mov [rax],rbp
    mov ecx,[r12+FIELD]
    mov [rax+8],ecx
    mov rcx,[r12+DELETE]
    mov [rax+12],rcx
    mov rcx,[r12+CUR_BEGIN]
    mov [rax+20],rcx
    mov [rax+28],r13d
    mov [rax+32],r14d
    mov [rax+36],ebx
    lea rdi,[rax+40]
    mov rsi,[r12+COMMIT]
    mov ecx,r13d
    rep movsb
    inc rdi
    mov rsi,[r12+PREEDIT]
    mov ecx,r14d
    rep movsb
    mov rdi,r12
    mov esi,11
    mov rdx,r15
    call aui_packet_push
    jmp 6f
5:  mov rdi,r12
    mov esi,10
    call aui_queue_event
6:  done
