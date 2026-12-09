/* One single-line controller. r12=field r13=event r14=view r15=edit
 * rbx=composition. Stack 32..71 is a Change or a Geometry and a Rect.
 * 80,84 are ordered document selection edges. 88 is display byte length. */
.intel_syntax noprefix
#include "../abi.inc"
.macro geometry
    mov ARG1,[r14]
    mov ARG2D,[r14+24]
    lea ARG3,[rsp+32]
    call aui_text_geometry
.endm
.macro no_overlap ptr,cap
    mov rax,\ptr
    sub rax,rdi
    jb 1f
    cmp rax,rcx
    jbe .Lno
    jmp 2f
1:  neg rax
    mov edx,\cap
    cmp rax,rdx
    jb .Lno
2:
.endm

begin_aui aui_field
    mov r12,ARG1
    mov r13,ARG2
    mov r14,ARG3
    test r12,r12
    jz .Lno
    test r13,r13
    jz .Lno
    mov r15,[r12]
    mov rbx,[r12+8]
    test r15,r15
    jz .Lno
    test rbx,rbx
    jz .Lno
    cmp dword ptr [rbx+16],0
    jle .Lno
    mov rdx,[r15]
    test rdx,rdx
    jz .Lno
    mov ecx,[r15+8]
    test ecx,ecx
    jle .Lno
    mov eax,[r15+12]
    cmp eax,ecx
    jae .Lno
    cmp byte ptr [rdx+rax],0
    jne .Lno
    mov esi,[r15+16]
    mov edi,[r15+20]
    cmp esi,edi
    jbe 1f
    xchg esi,edi
1:  cmp edi,eax
    ja .Lno
    mov [rsp+80],esi
    mov [rsp+84],edi
    mov rdx,[rbx]
    test rdx,rdx
    jz .Lno
    mov ecx,[rbx+20]
    test ecx,ecx
    jle .Lno
    mov ebp,[rbx+24]
    cmp ebp,ecx
    jae .Lno
    cmp byte ptr [rdx+rbp],0
    jne .Lno
    test ebp,ebp
    jz 2f
    cmp qword ptr [rbx+28],-1
    je 1f
    cmp [rbx+28],ebp
    ja .Lno
    cmp [rbx+32],ebp
    ja .Lno
1:  sub eax,edi
    add eax,esi
    add eax,ebp
    js .Lno
2:  mov [rsp+88],eax
    mov eax,[r13]
    cmp eax,1
    je .Lfocus
    cmp eax,2
    je .Lblur
    cmp eax,5
    je .Lrelease
    cmp eax,8
    je .Ldescription
    cmp eax,6
    je .Lkey
    cmp eax,7
    je .Lchange
    mov ecx,[r12+24]
    dec ecx
    cmp ecx,16383
    ja .Lno
    mov edx,[r12+28]
    dec edx
    cmp edx,16383
    ja .Lno
    cmp eax,9
    je .Ldescription
    cmp eax,3
    je .Ldown
    cmp eax,4
    jne .Lno
    cmp dword ptr [r12+36],0
    je .Lno
    cmp dword ptr [r12+32],0
    je .Lno
    jmp .Lhit
.Ldown:
    mov eax,[r13+4]
    sub eax,[r12+16]
    cmp eax,ecx
    ja .Lblur
    mov eax,[r13+8]
    sub eax,[r12+20]
    cmp eax,edx
    ja .Lblur
.Lhit:
    test r14,r14
    jz .Lno
    mov rax,[r14]
    test rax,rax
    jz .Lno
    cmp dword ptr [r14+24],0
    jle .Lno
    mov edx,[rax+12]
    mov [rsp+40],edx
    mov eax,[r13+4]
    mov ecx,65536
    cmp eax,ecx
    cmovg eax,ecx
    neg ecx
    cmp eax,ecx
    cmovl eax,ecx
    sub eax,[r12+16]
    add eax,[r15+24]
    mov [rsp+36],eax
    mov dword ptr [rsp+32],2
    geometry
    cmp eax,[rsp+88]
    ja .Lno
    test ebp,ebp
    jz 2f
    mov ecx,[rsp+80]
    cmp eax,ecx
    jbe 2f
    add ebp,ecx
    cmp eax,ebp
    jae 1f
    mov eax,ecx
    jmp 2f
1:  sub eax,ebp
    add eax,[rsp+84]
2:  mov edx,eax
    cmp dword ptr [r13],4
    je 3f
    test byte ptr [r13+16],1
    jz .Lselect
3:  mov edx,[r15+20]
.Lselect:
    mov [rsp+64],eax
    mov [rsp+68],edx
    mov ebp,3
    jmp .Llocal
.Lblur:
    cmp dword ptr [r12+32],0
    je .Lno
.Lcancel:
    mov ebp,4
.Llocal:
    mov rax,[rbx+8]
    mov [rsp+40],rax
    mov eax,[rbx+16]
    mov [rsp+48],eax
    mov [rsp+52],ebp
    lea ARG3,[rsp+32]
    jmp .Lsubmit
.Lchange:
    cmp dword ptr [r12+32],0
    je .Lno
    mov ARG3,[r13+24]
    test ARG3,ARG3
    jz .Lno
    mov ebp,[ARG3+20]
.Lsubmit:
    mov ARG1,r15
    mov ARG2,rbx
    call aui_transaction
    cmp eax,1
    jne .Ldone
    mov edx,[r13]
    cmp edx,3
    jne 1f
    cmp ebp,4
    je .Lunfocus
    jmp .Lcapture
1:
    cmp edx,4
    je .Lcapture
    cmp edx,2
    je .Lunfocus
    cmp ebp,2
    je .Lmutated
    cmp ebp,5
    je .Lmutated
    jmp .Lrelease
.Lcapture:
    mov dword ptr [r12+36],1
.Lfocus:
    mov dword ptr [r12+32],1
    jmp .Lok
.Lunfocus:
    mov dword ptr [r12+32],0
.Lrelease:
    mov dword ptr [r12+36],0
    jmp .Lok
.Lmutated:
    mov dword ptr [r12+36],0
    mov eax,2
    jmp .Ldone

.Lkey:
    cmp dword ptr [r12+32],0
    je .Lno
    mov eax,[r13+12]
    cmp eax,27
    je .Lcancel
    test ebp,ebp
    jnz .Lno
    test byte ptr [r13+16],2
    jz .Lcommand
    or eax,32
    cmp eax,'a'
    je .Lall
    cmp eax,'v'
    je .Lpaste
    cmp eax,'y'
    je .Lredo
    cmp eax,'z'
    je .Lundo
    cmp esi,edi
    je .Lno
    cmp eax,'c'
    je .Lcopy
    cmp eax,'x'
    jne .Lno
    mov eax,4
    jmp .Ldone
.Lcopy:
    mov eax,3
    jmp .Ldone
.Lpaste:
    mov eax,5
    jmp .Ldone
.Lundo:
    test byte ptr [r13+16],1
    jnz .Lredo
    mov eax,6
    jmp .Ldone
.Lredo:
    mov eax,7
    jmp .Ldone
.Lall:
    mov eax,7
.Lcommand:
    lea ecx,[rax-1]
    cmp ecx,6
    ja .Lno
    cmp qword ptr [rbx+8],-1
    je .Lno
    mov ebp,eax
    /* With a shaped view, step or erase at a provider boundary. */
    test r14,r14
    jz .Lscalar
    mov r8,[r14]
    test r8,r8
    jz .Lscalar
    mov ecx,[r14+24]
    test ecx,ecx
    jle .Lscalar
    cmp ebp,7
    je .Lscalar
    test ebp,3
    jz .Lscalar
    cmp ebp,3
    je .Lscalar
    cmp esi,edi
    je 1f
    cmp ebp,2
    ja .Lscalar
    test byte ptr [r13+16],1
    jz .Lscalar
1:  mov edx,[r15+16]
    xor eax,eax
    test ebp,1
    cmovz eax,[r15+12]
2:  xor r9d,r9d
3:  mov r10d,[r8+r9]
    cmp r10d,[r15+12]
    ja .Lno
    test ebp,1
    jz 4f
    cmp r10d,edx
    jae 5f
    cmp r10d,eax
    cmova eax,r10d
    jmp 5f
4:  cmp r10d,edx
    jbe 5f
    cmp r10d,eax
    cmovb eax,r10d
5:  add r9d,4
    cmp r9d,8
    jb 3b
    add r8,24
    dec ecx
    jnz 2b
    cmp ebp,2
    ja .Lremove
    mov edx,eax
    test byte ptr [r13+16],1
    jz .Lselect
    mov edx,[r15+20]
    jmp .Lselect
.Lremove:
    cmp eax,edx
    je .Lok
    mov rcx,[rbx]
    mov [rsp+32],rcx
    mov qword ptr [rsp+56],0
    sub eax,edx
    jns 1f
    neg eax
    mov [rsp+56],eax
    jmp 2f
1:  mov [rsp+60],eax
2:  mov ebp,2
    jmp .Llocal
.Lscalar:
    mov ARG1,r15
    mov ARG2D,ebp
    mov ARG3D,[r13+16]
    and ARG3D,1
    call aui_edit_key
    inc qword ptr [rbx+8]
    mov eax,[r15+12]
    cmp eax,[rsp+88]
    jne .Lmutated
    jmp .Lrelease

.Ldescription:
    test r14,r14
    jz .Lno
    mov eax,[rsp+88]
    mov [r14+36],eax
    mov ecx,[r12+32]
    test ebp,ebp
    jnz 1f
    mov rax,[r15+16]
    mov [r14+60],rax
    mov qword ptr [r14+68],-1
    jmp 3f
1:  mov [r14+68],esi
    lea eax,[rsi+rbp]
    mov [r14+72],eax
    mov eax,[rbx+28]
    mov edx,[rbx+32]
    test eax,eax
    jns 2f
    xor ecx,ecx
    xor eax,eax
    xor edx,edx
2:  add eax,esi
    add edx,esi
    mov [r14+60],eax
    mov [r14+64],edx
3:  mov [r14+76],ecx
    cmp dword ptr [r13],9
    je .Llayout
    mov rdi,[r14+16]
    mov eax,[r14+32]
    test rdi,rdi
    jnz 4f
    test eax,eax
    jz .Lok
    jmp .Lno
4:  mov ecx,[rsp+88]
    cmp eax,ecx
    jle .Lno
    no_overlap [r15],[r15+8]
    no_overlap [rbx],[rbx+20]
    mov rsi,[r15]
    test ebp,ebp
    jz 5f
    mov ecx,[rsp+80]
    rep movsb
    mov rsi,[rbx]
    mov ecx,ebp
    rep movsb
    mov esi,[rsp+84]
    add rsi,[r15]
    mov ecx,[r15+12]
    sub ecx,[rsp+84]
5:  inc ecx
    rep movsb
    jmp .Lok

.Llayout:
    mov dword ptr [rsp+32],3
    mov eax,[r14+60]
    mov [rsp+36],eax
    mov eax,[r13+20]
    mov [rsp+40],eax
    mov dword ptr [rsp+44],1
    lea rax,[r14+40]
    mov [rsp+48],rax
    geometry
    cmp eax,1
    jne .Lno
    mov dword ptr [rsp+32],4
    mov rax,[r14+60]
    mov [rsp+36],rax
    mov eax,[r14+28]
    mov [rsp+44],eax
    mov rax,[r14+8]
    mov [rsp+48],rax
    geometry
    test eax,eax
    js .Lno
    mov [r14+56],eax
    cmp eax,[r14+28]
    cmovg eax,[r14+28]
    mov ebp,eax
    mov dword ptr [rsp+32],1
    mov dword ptr [rsp+44],1
    lea rax,[rsp+56]
    mov [rsp+48],rax
    geometry
    mov eax,[rsp+56]
    add eax,[rsp+64]
    sub eax,[r12+24]
    inc eax
    xor ecx,ecx
    test eax,eax
    cmovs eax,ecx
    cmp eax,[r15+24]
    cmovg eax,[r15+24]
    mov [r15+24],eax
    mov ARG1,r15
    mov ARG2D,[r14+40]
    mov ARG3D,[r12+24]
    call aui_edit_reveal
    lea rdi,[r14+40]
    mov rsi,[r14+8]
.Lrect:
    mov eax,[rdi]
    sub eax,[r15+24]
    xor edx,edx
.Laxis:
    mov r8d,[r12+24+rdx]
    mov ecx,eax
    add ecx,[rdi+8+rdx]
    cmp ecx,r8d
    cmovg ecx,r8d
    xor r9d,r9d
    test eax,eax
    cmovs eax,r9d
    cmp eax,r8d
    cmovg eax,r8d
    sub ecx,eax
    cmovs ecx,r9d
    add eax,[r12+16+rdx]
    mov [rdi+rdx],eax
    mov [rdi+8+rdx],ecx
    test edx,edx
    jnz 1f
    mov edx,4
    mov eax,[rdi+4]
    jmp .Laxis
1:  test ebp,ebp
    jz .Lok
    dec ebp
    mov rdi,rsi
    add rsi,16
    jmp .Lrect
.Lno:
    xor eax,eax
    jmp .Ldone
.Lok:
    mov eax,1
.Ldone:
    end_aui aui_field
