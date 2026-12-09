.intel_syntax noprefix
#include "../abi.inc"

#if !defined(AUI_SELECT) || defined(AUI_USE_TEXTINDEX)
/* Walk all of the supplied span, including bytes after the requested
 * position. Four counters in unit order: bytes, UTF-16, scalars, clusters. */
begin_aui aui_text_index
    mov r12,ARG1
    mov r15d,ARG2D
    mov ebx,ARG3D
    mov ebp,ARG4D
    test r12,r12
    jz .Linvalid
    test r15d,r15d
    js .Linvalid
    cmp ebx,3
    ja .Linvalid
    cmp ebp,3
    ja .Linvalid
    mov r14d,[r12+20]
    test r14d,r14d
    js .Linvalid
    xor r13d,r13d
    cmp ebx,3
    je .Lmap
    cmp ebp,3
    jne .Lstart
.Lmap:
    mov r13,[r12+8]
    test r13,r13
    jz .Linvalid
    mov eax,[r12+16]
    test eax,eax
    jle .Linvalid
    mov [rsp+48],eax
    cmp dword ptr [r13],0
    jne .Linvalid
.Lstart:
    mov r12,[r12]
    test r12,r12
    jz .Linvalid
    xor edi,edi
    xor esi,esi
    mov [rsp+36],edi
    mov [rsp+40],edi
    mov r11d,-1
.Lpoint:
    mov [rsp+32],edi
    test r13,r13
    jz .Lmatch
    cmp esi,[rsp+48]
    jae .Linvalid
    mov dword ptr [rsp+44],-1
    cmp [r13+rsi*4],edi
    jl .Linvalid
    jne .Lmatch
    mov [rsp+44],esi
    inc esi
.Lmatch:
    cmp [rsp+32+rbx*4],r15d
    cmove r11d,[rsp+32+rbp*4]
    cmp edi,r14d
    je .Lend
    movzx eax,byte ptr [r12+rdi]
    test eax,eax
    jz .Linvalid
    inc edi
    inc dword ptr [rsp+36]
    inc dword ptr [rsp+40]
    cmp eax,128
    jb .Lpoint
    cmp eax,194
    jb .Linvalid
    cmp eax,244
    ja .Linvalid
    cmp edi,r14d
    jae .Linvalid
    movzx edx,byte ptr [r12+rdi]
    mov ecx,1
    cmp eax,224
    jb .Lcont
    lea ecx,[rcx+1]
    jne 1f
    cmp edx,160
    jb .Linvalid
1:  cmp eax,237
    jne 2f
    cmp edx,160
    jae .Linvalid
2:  cmp eax,240
    jb .Lcont
    lea ecx,[rcx+1]
    inc dword ptr [rsp+36]
    cmp eax,240
    jne 3f
    cmp edx,144
    jb .Linvalid
3:  cmp eax,244
    jne .Lcont
    cmp edx,144
    jae .Linvalid
.Lcont:
    cmp edi,r14d
    jae .Linvalid
    mov al,[r12+rdi]
    and al,192
    cmp al,128
    jne .Linvalid
    inc edi
    dec ecx
    jnz .Lcont
    jmp .Lpoint
.Lend:
    test r13,r13
    jz 1f
    cmp esi,[rsp+48]
    jne .Linvalid
1:  mov eax,r11d
    jmp .Lreturn
.Linvalid:
    mov eax,-1
.Lreturn:
    end_aui aui_text_index
#endif

#if !defined(AUI_SELECT) || defined(AUI_USE_TRANSACTION)
/* r12=editor, r13=composition, r14=change, r15=preedit buffer.
 * The editor text is never changed before all fallible checks complete. */
begin_aui aui_transaction
    mov r12,ARG1
    mov r13,ARG2
    mov r14,ARG3
    test r12,r12
    jz .Lreject
    test r13,r13
    jz .Lreject
    test r14,r14
    jz .Lreject
    mov eax,[r13+16]
    test eax,eax
    jle .Lreject
    cmp eax,[r14+16]
    jne .Lstale
    mov rax,[r13+8]
    cmp rax,[r14+8]
    jne .Lstale
    cmp rax,-1
    je .Lreject
    mov r15,[r13]
    test r15,r15
    jz .Lreject
    mov ebp,[r13+20]
    test ebp,ebp
    jle .Lreject
    mov eax,[r13+24]
    cmp eax,ebp
    jae .Lreject
    cmp byte ptr [r15+rax],0
    jne .Lreject
    mov rdi,[r12]
    test rdi,rdi
    jz .Lreject
    mov ecx,[r12+8]
    test ecx,ecx
    jle .Lreject
    mov ebx,[r12+12]
    cmp ebx,ecx
    jae .Lreject
    cmp byte ptr [rdi+rbx],0
    jne .Lreject
    mov rax,r15
    sub rax,rdi
    jb 1f
    cmp rax,rcx
    jb .Lreject
    jmp 2f
1:  neg rax
    cmp rax,rbp
    jb .Lreject
2:  mov eax,[r14+20]
    cmp eax,4
    je .Lclear
    cmp eax,3
    je .Lcheck
    cmp eax,1
    je .Lpreedit
    cmp eax,2
    je .Lcommit
    cmp eax,5
    jne .Lreject
    cmp dword ptr [r13+24],0
    jne .Lstale
    cmp qword ptr [r14+24],0
    jne .Lreject
.Lcommit:
    mov ARG1,r12
    mov ARG2D,[r14+24]
    mov ARG3D,[r14+28]
    mov ARG4,[r14]
    call aui_edit_apply_ime
    test eax,eax
    jz .Lreject
    jmp .Lclear
.Lpreedit:
    mov rdi,[r14]
    test rdi,rdi
    jz .Lreject
    xor ebx,ebx
1:  cmp ebx,ebp
    jae .Lreject
    cmp byte ptr [rdi+rbx],0
    je .Lcheck
    inc ebx
    jmp 1b
.Lcheck:
    mov [rsp+32],rdi
    mov qword ptr [rsp+40],0
    mov dword ptr [rsp+48],0
    mov [rsp+52],ebx
    lea ARG1,[rsp+32]
    xor ARG2D,ARG2D
    xor ARG3D,ARG3D
    xor ARG4D,ARG4D
    call aui_text_index
    test eax,eax
    jnz .Lreject
    mov rdi,[rsp+32]
    mov eax,[r14+32]
    mov edx,[r14+36]
    cmp dword ptr [r14+20],1
    jne .Lbounds
    cmp qword ptr [r14+32],-1
    je .Lcopy
.Lbounds:
    cmp eax,ebx
    ja .Lreject
    cmp edx,ebx
    ja .Lreject
    mov cl,[rdi+rax]
    and cl,192
    cmp cl,128
    je .Lreject
    mov cl,[rdi+rdx]
    and cl,192
    cmp cl,128
    je .Lreject
    cmp dword ptr [r14+20],1
    je .Lcopy
    mov rax,[r14+32]
    mov [r12+16],rax
    jmp .Lclear
.Lcopy:
    mov rsi,rdi
    mov rdi,r15
    lea ecx,[rbx+1]
    cmp rdi,rsi
    jbe 1f
    add rdi,rbx
    add rsi,rbx
    std
1:  rep movsb
    cld
    mov rax,[r14+32]
    mov [r13+28],rax
    mov [r13+24],ebx
    jmp .Lsuccess
.Lclear:
    mov byte ptr [r15],0
    mov qword ptr [r13+24],0
    mov dword ptr [r13+32],0
.Lsuccess:
    inc qword ptr [r13+8]
    mov eax,1
    jmp .Ldone
.Lstale:
    mov eax,-1
    jmp .Ldone
.Lreject:
    xor eax,eax
.Ldone:
    end_aui aui_transaction
#endif
