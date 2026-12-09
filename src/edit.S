.intel_syntax noprefix
#include "abi.inc"
/* AuiEdit: caller buffer, capacity, byte length, caret, anchor, pixel offset. */
.equ CAP, 8
.equ LEN, 12
.equ CUR, 16
.equ ANC, 20
.equ OFF, 24
begin_aui aui_edit_init
    xor eax,eax
    test ARG1,ARG1
    jz 1f
    test ARG2,ARG2
    jz 1f
    test ARG3D,ARG3D
    jle 1f
    mov [ARG1],ARG2
    mov [ARG1+CAP],ARG3D
    pxor xmm0,xmm0
    movdqu [ARG1+LEN],xmm0
    mov byte ptr [ARG2],0
    inc eax
1:  end_aui aui_edit_init

#if !defined(AUI_SELECT) || defined(AUI_USE_MULTILINE)
/* Share the validator and replacement loop without changing AuiEdit's ABI.
 * Each entry uses the identical begin_aui frame and the same epilogue. */
begin_aui aui_edit_insert_lines
    mov r11d,1
    jmp .Linsert_common
end_aui aui_edit_insert_lines
#endif
begin_aui aui_edit_insert
#if !defined(AUI_SELECT) || defined(AUI_USE_MULTILINE)
    xor r11d,r11d
.Linsert_common:
#endif
    mov r12,ARG1
    mov r13,ARG2
    test r13,r13
    jz .Lreject
    mov ebx,[r12+CUR]
    mov ebp,[r12+ANC]
    cmp ebx,ebp
    jle 1f
    xchg ebx,ebp
1:  mov r14d,[r12+CAP]
    sub r14d,[r12+LEN]
    add r14d,ebp
    sub r14d,ebx
    xor r15d,r15d
/* Validate first, leaving the old selection intact on any error.
 * Constrain second byte for overlong forms, C1, surrogates and U+10FFFF. */
.Lscan:
    cmp r15d,r14d
    jae .Lreject
    movzx eax,byte ptr [r13+r15]
    test eax,eax
    jz .Lreplace
    inc r15d
#if !defined(AUI_SELECT) || defined(AUI_USE_MULTILINE)
    test r11d,r11d
    jz 1f
    cmp eax,9
    je .Lscan
    cmp eax,10
    je .Lscan
1:
#endif
    cmp eax,32
    jb .Lreject
    cmp eax,127
    jb .Lscan
    cmp eax,194
    jb .Lreject
    cmp eax,244
    ja .Lreject
    movzx edx,byte ptr [r13+r15]
    mov ecx,1
    cmp eax,194
    je .Lmin160
    cmp eax,224
    jb .Lcont
    mov ecx,2
    je .Lmin160
    cmp eax,237
    jne 1f
    cmp edx,160
    jae .Lreject
1:  cmp eax,240
    jb .Lcont
    mov ecx,3
    jne 2f
    cmp edx,144
    jb .Lreject
2:  cmp eax,244
    jne .Lcont
    cmp edx,144
    jae .Lreject
    jmp .Lcont
.Lmin160:
    cmp edx,160
    jb .Lreject
.Lcont:
    mov al,[r13+r15]
    and al,0xc0
    cmp al,0x80
    jne .Lreject
    inc r15d
    dec ecx
    jnz .Lcont
    jmp .Lscan
.Lreplace:
    mov r8,[r12]
    mov ecx,[r12+LEN]
    sub ecx,ebp
    lea eax,[rbx+r15]
    mov [r12+CUR],eax
    mov [r12+ANC],eax
    lea rdi,[r8+rax]
    lea rsi,[r8+rbp]
    add eax,ecx
    mov [r12+LEN],eax
    cmp rdi,rsi
    je .Lcopy
    jb .Lforward
    add rsi,rcx
    add rdi,rcx
    std
.Lforward:
    inc ecx
    rep movsb
    cld
.Lcopy:
    lea rdi,[r8+rbx]
    mov rsi,r13
    mov ecx,r15d
    rep movsb
    mov eax,1
    jmp .Linserted
.Lreject:
    xor eax,eax
.Linserted:
    end_aui aui_edit_insert

begin_aui aui_edit_move
    mov r12,ARG1
    mov eax,ARG2D
    mov r10d,ARG3D
    xor ecx,ecx
    test eax,eax
    cmovl eax,ecx
    cmp eax,[r12+LEN]
    cmovg eax,[r12+LEN]
    mov r11,[r12]
1:  test eax,eax
    jz 2f
    mov cl,[r11+rax]
    and cl,0xc0
    cmp cl,0x80
    jne 2f
    dec eax
    jmp 1b
2:  mov [r12+CUR],eax
    test r10d,r10d
    jnz 3f
    mov [r12+ANC],eax
3:  end_aui aui_edit_move

begin_aui aui_edit_key
    mov r12,ARG1
    mov ebx,ARG2D
    mov ebp,ARG3D
    mov eax,[r12+CUR]
    mov r10d,[r12+ANC]
    cmp ebx,7
    jne 1f
    mov dword ptr [r12+ANC],0
    mov eax,[r12+LEN]
    mov [r12+CUR],eax
    jmp .Lkeydone
1:  cmp ebx,3
    jne 2f
    xor eax,eax
    jmp .Lmove
2:  cmp ebx,4
    jne 3f
    mov eax,[r12+LEN]
    jmp .Lmove
3:  cmp ebx,6
    ja .Lkeydone
    test ebx,ebx
    jz .Lkeydone
    cmp ebx,5
    jb .Larrow
    cmp eax,r10d
    jne .Lerase
    mov ebp,1
.Larrow:
    test ebp,ebp
    jnz .Lstep
    cmp eax,r10d
    je .Lstep
    cmp ebx,1
    jne 4f
    cmp eax,r10d
    cmovg eax,r10d
    jmp .Lmove
4:  cmp eax,r10d
    cmovl eax,r10d
    jmp .Lmove
.Lstep:
    test ebx,1
    jz .Lright
    dec eax
    jmp .Lmove
.Lright:
    mov r11,[r12]
5:  cmp eax,[r12+LEN]
    jge .Lmove
    inc eax
    mov cl,[r11+rax]
    and cl,0xc0
    cmp cl,0x80
    je 5b
.Lmove:
    mov ARG1,r12
    mov ARG2D,eax
    mov ARG3D,ebp
    call aui_edit_move
    cmp ebx,5
    jb .Lkeydone
.Lerase:
    mov byte ptr [rsp+40],0
    mov ARG1,r12
    lea ARG2,[rsp+40]
    call aui_edit_insert
.Lkeydone:
    end_aui aui_edit_key

begin_aui aui_edit_reveal
    mov r12,ARG1
    mov eax,ARG2D
    mov r10d,ARG3D
    test eax,eax
    js 1f
    test r10d,r10d
    jle 1f
    cmp eax,[r12+OFF]
    jl 2f
    sub eax,r10d
    inc eax
    cmp eax,[r12+OFF]
    jl 1f
2:  mov [r12+OFF],eax
1:  end_aui aui_edit_reveal

/* 168 bytes of saved registers and locals precede the return address.
 * Preserve host-shaped caret and anchor positions across raster calls. */
#if !defined(AUI_SELECT) || defined(AUI_USE_EDITPAINT)
begin_aui aui_edit_paint
    mov r12,ARG1
    mov r13,ARG2
    mov r14,ARG3
    mov r15,ARG4
#ifdef _WIN32
    mov ebx,[rsp+208]
    mov ebp,[rsp+216]
    mov esi,[rsp+224]
    mov eax,[rsp+232]
    mov rdi,[rsp+240]
#else
    mov ebx,r8d
    mov ebp,r9d
    mov esi,[rsp+176]
    mov eax,[rsp+184]
    mov rdi,[rsp+192]
#endif
    mov [rsp+68],esi
    mov r10d,[r15+OFF]
    mov [rsp+72],r10d
    mov r15,rdi
    mov [rsp+64],eax
    mov ARG1,r12
    mov ARG2,r13
    mov ARG3D,6
    mov ARG4D,[r15+12]
    cmp dword ptr [rsp+68],0
    jz 1f
    mov ARG4D,[r15+20]
1:  call aui_round
    movdqu xmm0,[r13]
    movdqu [rsp+40],xmm0
    inc dword ptr [rsp+40]
    inc dword ptr [rsp+44]
    sub dword ptr [rsp+48],2
    jle .Lpaintdone
    sub dword ptr [rsp+52],2
    jle .Lpaintdone
    mov ARG1,r12
    lea ARG2,[rsp+40]
    mov ARG3D,5
    mov ARG4D,[r15]
    call aui_round
    cmp dword ptr [rsp+68],0
    jz .Lpaintdone
    movdqu xmm0,[r14]
    movdqu [rsp+40],xmm0
    mov edx,[r14+8]
    test edx,edx
    jle .Lpaintdone
    xor eax,eax
    sub ebx,[rsp+72]
    cmovs ebx,eax
    sub ebp,[rsp+72]
    cmovs ebp,eax
    cmp ebx,edx
    cmovg ebx,edx
    cmp ebp,edx
    cmovg ebp,edx
    cmp ebx,ebp
    je .Lcaret
    mov eax,ebx
    cmovg eax,ebp
    add [rsp+40],eax
    sub ebp,ebx
    jns 2f
    neg ebp
2:  mov [rsp+48],ebp
    mov ARG1,r12
    lea ARG2,[rsp+40]
    xor ARG3D,ARG3D
    mov ARG4D,[r15+4]
    call aui_round
.Lcaret:
    cmp dword ptr [rsp+64],0
    je .Lpaintdone
    cmp ebx,[r14+8]
    jge .Lpaintdone
    add ebx,[r14]
    mov [rsp+40],ebx
    mov dword ptr [rsp+48],1
    mov ARG1,r12
    lea ARG2,[rsp+40]
    xor ARG3D,ARG3D
    mov ARG4D,[r15+16]
    call aui_round
.Lpaintdone:
    end_aui aui_edit_paint
#endif
