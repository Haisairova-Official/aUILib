/* Pango/Cairo adapter, Linux SysV. No font cache or global context owned by
 * aUILib. Measurement uses a one-pixel image so shaping matches rendering. */
.intel_syntax noprefix
#include "../abi.inc"
.section .rodata
.Lsans: .asciz "sans"
.Lscale: .double 255.0
.text
.globl aui_text_measure
.type aui_text_measure,@function
aui_text_measure:
    test rdx,rdx
    jz .Linvalid
    mov rcx,rsi
    mov rsi,rdx
    mov rdx,rdi
    xor edi,edi
    jmp .Ltext
.size aui_text_measure,.-aui_text_measure
.Linvalid:
    xor eax,eax
    ret
.globl aui_label
.type aui_label,@function
aui_label:
    test rdi,rdi
    jz .Linvalid
    test rsi,rsi
    jz .Linvalid
    cmp qword ptr [rdi],0
    je .Linvalid
    mov eax,[rdi+8]
    dec eax
    cmp eax,16383
    ja .Linvalid
    mov eax,[rdi+12]
    dec eax
    cmp eax,16383
    ja .Linvalid
    mov eax,[rdi+16]
    cmp eax,[rdi+8]
    jl .Linvalid
    cmp eax,0x1fffffff
    ja .Linvalid
    mov eax,[rsi+8]
    dec eax
    cmp eax,16383
    ja .Linvalid
    mov eax,[rsi+12]
    dec eax
    cmp eax,16383
    ja .Linvalid
.Ltext:
    test rdx,rdx
    jz .Linvalid
    test rcx,rcx
    jz .Linvalid
    mov eax,[rcx+8]
    dec eax
    cmp eax,16383
    ja .Linvalid
    push rbx
    push rbp
    push r12
    push r13
    push r14
    push r15
    sub rsp,40
    mov r12,rdi
    mov r13,rsi
    mov r14,rdx
    mov r15,rcx
    mov dword ptr [rsp+16],0
    test rdi,rdi
    jz 1f
    mov r8d,[rdi+16]
    shl r8d,2
    mov ecx,[rdi+12]
    mov edx,[rdi+8]
    xor esi,esi
    mov rdi,[rdi]
    call cairo_image_surface_create_for_data@PLT
    jmp 2f
1:  xor edi,edi
    mov esi,1
    mov edx,1
    call cairo_image_surface_create@PLT
2:  mov [rsp+8],rax
    mov rdi,rax
    call cairo_create@PLT
    mov rbx,rax
    mov rdi,rax
    call cairo_status@PLT
    test eax,eax
    jnz .Lcleanup
    mov rdi,rbx
    call pango_cairo_create_layout@PLT
    mov rbp,rax
    call pango_font_description_new@PLT
    mov [rsp+24],rax
    mov rdi,rax
    mov rsi,[r15]
    test rsi,rsi
    jnz 3f
    lea rsi,[rip+.Lsans]
3:  call pango_font_description_set_family@PLT
    mov rdi,[rsp+24]
    mov eax,[r15+8]
    shl eax,10
    cvtsi2sd xmm0,eax
    call pango_font_description_set_absolute_size@PLT
    mov rdi,[rsp+24]
    mov esi,[r15+12]
    call pango_font_description_set_weight@PLT
    mov rdi,rbp
    mov rsi,[rsp+24]
    call pango_layout_set_font_description@PLT
    mov rdi,[rsp+24]
    call pango_font_description_free@PLT
    mov rdi,rbp
    mov esi,1
    call pango_layout_set_single_paragraph_mode@PLT
    mov rdi,rbp
    mov rsi,r14
    mov edx,-1
    call pango_layout_set_text@PLT
    test r12,r12
    jz .Lmeasure
    test dword ptr [r15+20],4
    jz .Lmeasure
    mov rdi,rbp
    mov esi,[r13+8]
    shl esi,10
    call pango_layout_set_width@PLT
    mov rdi,rbp
    mov esi,3
    call pango_layout_set_ellipsize@PLT
.Lmeasure:
    mov rdi,rbp
    mov rsi,rsp
    lea rdx,[rsp+4]
    call pango_layout_get_pixel_size@PLT
    test r12,r12
    jnz .Ldraw
    mov qword ptr [r13],0
    mov rax,[rsp]
    mov [r13+8],rax
    jmp .Lok
.Ldraw:
    mov rdi,rbx
    cvtsi2sd xmm0,dword ptr [r13]
    cvtsi2sd xmm1,dword ptr [r13+4]
    cvtsi2sd xmm2,dword ptr [r13+8]
    cvtsi2sd xmm3,dword ptr [r13+12]
    call cairo_rectangle@PLT
    mov rdi,rbx
    call cairo_clip@PLT
    mov eax,[r13+8]
    sub eax,[rsp]
    test dword ptr [r15+20],2
    jnz 4f
    sar eax,1
    test dword ptr [r15+20],1
    jnz 4f
    xor eax,eax
4:  add eax,[r13]
    cvtsi2sd xmm0,eax
    mov eax,[r13+12]
    sub eax,[rsp+4]
    sar eax,1
    add eax,[r13+4]
    cvtsi2sd xmm1,eax
    mov rdi,rbx
    call cairo_move_to@PLT
    movzx eax,byte ptr [r15+18]
    cvtsi2sd xmm0,eax
    movzx eax,byte ptr [r15+17]
    cvtsi2sd xmm1,eax
    movzx eax,byte ptr [r15+16]
    cvtsi2sd xmm2,eax
    movzx eax,byte ptr [r15+19]
    cvtsi2sd xmm3,eax
    movsd xmm4,[rip+.Lscale]
    divsd xmm0,xmm4
    divsd xmm1,xmm4
    divsd xmm2,xmm4
    divsd xmm3,xmm4
    mov rdi,rbx
    call cairo_set_source_rgba@PLT
    mov rdi,rbx
    mov rsi,rbp
    call pango_cairo_show_layout@PLT
    mov rdi,[rsp+8]
    call cairo_surface_flush@PLT
    mov rdi,rbx
    call cairo_status@PLT
    test eax,eax
    jnz .Lunref
.Lok:
    mov dword ptr [rsp+16],1
.Lunref:
    mov rdi,rbp
    call g_object_unref@PLT
.Lcleanup:
    mov rdi,rbx
    call cairo_destroy@PLT
    mov rdi,[rsp+8]
    call cairo_surface_destroy@PLT
    mov eax,[rsp+16]
    add rsp,40
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbp
    pop rbx
    ret
.size aui_label,.-aui_label
