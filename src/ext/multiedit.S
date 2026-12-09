.intel_syntax noprefix
#include "../abi.inc"
/* r12 model, r13 event, r14 live editor, r15 IME, ebp command, rbx change.
 * Locals at 32..71 hold either a geometry and its caret or a SELECT. */
.macro multi_geom
    mov ARG1,[r12+24]
    mov ARG2D,[r12+40]
    lea ARG3,[rsp+32]
    call aui_text_geometry
.endm
.macro multi_history command
    mov ARG1,[r12+16]
    mov ARG2,r14
    mov ARG3,r15
    mov ARG4D,\command
    call aui_history
.endm
.macro multi_tx
    mov ARG1,r14
    mov ARG2,r15
    mov ARG3,rbx
    call aui_transaction
.endm

begin_aui aui_multi_edit
    mov r12,ARG1
    mov r13,ARG2
    test r12,r12
    jz .Lreject
    test r13,r13
    jz .Lreject
    mov ebp,[r13]
    cmp ebp,1
    jne .Ldispatch
    mov ARG1,[r12+24]
    mov ARG2D,[r12+40]
    mov ARG3,[r12+32]
    lea ARG4,[r12+44]
    call aui_soft_wrap
    jmp .Ldone
.Ldispatch:
    mov r14,[r12]
    mov r15,[r12+8]
    test r14,r14
    jz .Lreject
    test r15,r15
    jz .Lreject
    cmp ebp,2
    je .Lchange
    jb .Lreject
    cmp ebp,4
    ja .Lview
    multi_history ebp
    jmp .Ldone

.Lchange:
    mov rbx,[r13+32]
    test rbx,rbx
    jz .Lreject
    mov eax,[rbx+20]
    cmp eax,5
    je .Lpaste
    cmp eax,2
    je .Lbegin
    multi_tx
    jmp .Ldone
.Lpaste:
    /* The single-line transaction deliberately rejects LF and tab. */
    mov eax,[r15+16]
    cmp eax,[rbx+16]
    jne .Lstale
    mov rax,[r15+8]
    cmp rax,[rbx+8]
    jne .Lstale
    cmp dword ptr [r15+24],0
    jne .Lstale
    cmp rax,-1
    je .Lreject
    cmp qword ptr [rbx+24],0
    jne .Lreject
    mov eax,[r14+12]
    cmp [r14+16],eax
    ja .Lreject
    cmp [r14+20],eax
    ja .Lreject
    mov rax,[rbx]
    sub rax,[r14]
    mov edx,[r14+8]
    cmp rax,rdx
    jb .Lreject
.Lbegin:
    multi_history 1
    test eax,eax
    jz .Ldone
    cmp dword ptr [rbx+20],5
    je .Llines
    multi_tx
    jmp .Lend
.Llines:
    mov ARG1,r14
    mov ARG2,[rbx]
    call aui_edit_insert_lines
    test eax,eax
    jz .Lend
    inc qword ptr [r15+8]
    mov qword ptr [r15+28],0
.Lend:
    mov ebp,eax
    multi_history 2
    mov eax,ebp
    jmp .Ldone

.Lview:
    cmp ebp,9
    ja .Lreject
    mov eax,[r13+20]
    mov [rsp+44],eax
    mov rax,[r13+24]
    mov [rsp+48],rax
    mov rax,[r14+16]
    mov [rsp+36],rax
    mov dword ptr [rsp+32],4
    cmp ebp,5
    je .Lrects
    mov dword ptr [rsp+32],3
    mov eax,[r13+16]
    mov [rsp+40],eax
    cmp ebp,6
    je .Lrects
    cmp dword ptr [r15+24],0
    jne .Lreject
    mov rax,[r13+4]
    cmp ebp,7
    je .Lhit
    mov dword ptr [rsp+44],1
    lea rax,[rsp+56]
    mov [rsp+48],rax
    multi_geom
    cmp eax,1
    jne .Lreject
    mov eax,-1
    cmp ebp,8
    je 1f
    mov eax,[rsp+68]
1:  add [rsp+60],eax
    mov rax,[rsp+56]
.Lhit:
    mov [rsp+36],rax
    mov dword ptr [rsp+32],2
    multi_geom
    test eax,eax
    js .Lreject
    lea rbx,[rsp+32]
    mov [rbx+32],eax
    cmp dword ptr [r13+12],0
    je 1f
    mov eax,[r14+20]
1:  mov [rbx+36],eax
    mov rax,[r15+8]
    mov [rbx+8],rax
    mov eax,[r15+16]
    mov [rbx+16],eax
    mov dword ptr [rbx+20],3
    multi_tx
    jmp .Ldone
.Lrects:
    multi_geom
    jmp .Ldone
.Lstale:
    mov eax,-1
    jmp .Ldone
.Lreject:
    xor eax,eax
.Ldone:
    end_aui aui_multi_edit
