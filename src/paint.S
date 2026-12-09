.intel_syntax noprefix
#include "abi.inc"

#if !defined(AUI_SELECT) || defined(AUI_USE_LEGACY)
/* Legacy ABI: supply a fifth argument of 96 without touching the caller's
 * stack. The SysV form can tail-call using its fifth integer register. */
.text
.globl aui_paint
#ifdef _WIN32
.seh_proc aui_paint
aui_paint:
    sub rsp, 40
    .seh_stackalloc 40
    .seh_endprologue
    mov DWORD PTR [rsp+32], 96
    call aui_paint_dpi
    add rsp, 40
    ret
.seh_endproc
#else
.type aui_paint, @function
aui_paint:
    mov r8d, 96
    jmp aui_paint_dpi
.size aui_paint, .-aui_paint
#endif
#endif
/* Local rectangle at rsp+40. r12 = surface, r13 = control, r14 = theme.
 * Convert only internal metrics. Caller bounds already use device pixels.
 * The slider travel inset is round(9*dpi/96), the same as in aui_event_dpi. */
.equ HOVER_GROW, 72
.equ RING_WIDTH, 76
.equ INSET_4, 80
.equ BUTTON_RADIUS, 84
.equ THUMB_RADIUS, 88

.macro metric dip, slot
    imul eax, edi, \dip
    add eax, 48
    xor edx, edx
    div ecx
    mov [rsp+\slot], eax
.endm
.macro rect_copy
    movdqu xmm0, [r13]
    movdqu [rsp+40], xmm0
.endm
.macro inset slot, outward=0
    mov eax, [rsp+\slot]
    .if \outward
    neg eax
    .endif
    add [rsp+40], eax
    add [rsp+44], eax
    add eax, eax
    sub [rsp+48], eax
    sub [rsp+52], eax
.endm
.macro paint radius, color
    mov ARG1, r12
    lea ARG2, [rsp+40]
    mov ARG3D, \radius
    mov ARG4D, \color
    call aui_round
.endm
begin_aui aui_paint_dpi
    mov r12, ARG1
    mov r13, ARG2
    mov r14, ARG3
    mov r15d, ARG4D
    test r13, r13
    jz .Ldone
    test r14, r14
    jz .Ldone
#ifdef _WIN32
    mov edi, [rsp+168+40]
#else
    mov edi, r8d
#endif
    mov eax, 48
    cmp edi, eax
    cmovl edi, eax
    mov eax, 768
    cmp edi, eax
    cmovg edi, eax
    mov ecx, 96
#if !defined(AUI_SELECT) || defined(AUI_USE_SWITCH) || defined(AUI_USE_SLIDER)
    metric 1, HOVER_GROW
#endif
    metric 2, RING_WIDTH
#if !defined(AUI_SELECT) || defined(AUI_USE_SWITCH) || defined(AUI_USE_SLIDER)
    metric 4, INSET_4
#endif
    metric 8, BUTTON_RADIUS
#if !defined(AUI_SELECT) || defined(AUI_USE_SLIDER)
    metric 9, THUMB_RADIUS
#endif
    mov ebx, [r14]
    test r15d, 1
    cmovnz ebx, [r14+4]
    test r15d, 2
    cmovnz ebx, [r14+8]
    mov ebp, [r13+16]
#if !defined(AUI_SELECT) || defined(AUI_USE_CHECKBOX)
    cmp ebp,4
    je .Lchoice
#endif
#if !defined(AUI_SELECT) || defined(AUI_USE_RADIO)
    cmp ebp,5
    je .Lchoice
#endif
#if !defined(AUI_SELECT) || defined(AUI_USE_SLIDER)
    cmp ebp, 3
    je .Lslider
#endif
    cmp ebp, 1
    jl .Ldone
#if !defined(AUI_SELECT) || defined(AUI_USE_SWITCH)
    cmp ebp, 2
    jg .Ldone
#else
    jne .Ldone
#endif
    rect_copy
    test r15d, 4
    jz .Lbody
    inset RING_WIDTH, 1
    mov eax, [rsp+BUTTON_RADIUS]
    add eax, [rsp+RING_WIDTH]
#if !defined(AUI_SELECT) || defined(AUI_USE_SWITCH)
    cmp ebp, 1
    je .Lring
    mov eax, 16384
.Lring:
#endif
    paint eax, [r14+20]
    rect_copy
.Lbody:
#if !defined(AUI_SELECT) || defined(AUI_USE_SWITCH)
    cmp ebp, 2
    je .Lswitch
#endif
    paint [rsp+BUTTON_RADIUS], ebx
    jmp .Ldone
#if !defined(AUI_SELECT) || defined(AUI_USE_SWITCH)
.Lswitch:
    mov ebp, [r13+20]
    test r15d, 8
    jnz .Lposition
    test ebp, ebp
    setne al
    movzx ebp, al
    imul ebp, ebp, 1000
.Lposition:
    xor eax, eax
    test ebp, ebp
    cmovs ebp, eax
    mov eax, 1000
    cmp ebp, eax
    cmovg ebp, eax
    mov eax, [r14+12]
    mov [rsp+64], eax
    mov [rsp+68], ebx
    imul eax, ebp, 256
    add eax, 500
    xor edx, edx
    mov ecx, 1000
    div ecx
    lea ARG1, [rsp+64]
    lea ARG2, [rsp+68]
    mov ARG3D, 1
    mov ARG4D, eax
    call aui_crossfade
    paint 16384, [rsp+64]
    inset INSET_4
    mov eax, [rsp+48]
    sub eax, [rsp+52]
    imul eax, ebp
    add eax, 500
    cdq
    mov ecx, 1000
    idiv ecx
    add [rsp+40], eax
    mov eax, [rsp+52]
    mov [rsp+48], eax
    test r15d, 3
    jz .Ldrawknob
    inset HOVER_GROW, 1
.Ldrawknob:
    paint 16384, [r14+16]
    jmp .Ldone
#endif
#if !defined(AUI_SELECT) || defined(AUI_USE_SLIDER)
.Lslider:
    mov ebp, [r13+8]
    sub ebp, [rsp+THUMB_RADIUS]
    sub ebp, [rsp+THUMB_RADIUS]
    jle .Ldone
    mov eax, [r13+20]
    xor edx, edx
    test eax, eax
    cmovs eax, edx
    mov ecx, 100
    cmp eax, ecx
    cmovg eax, ecx
    imul eax, ebp
    add eax, 50
    div ecx
    mov [rsp+60], eax
    mov eax, [r13]
    add eax, [rsp+THUMB_RADIUS]
    mov [rsp+40], eax
    mov eax, [r13+12]
    sar eax, 1
    add eax, [r13+4]
    mov [rsp+56], eax
    mov ecx, [rsp+INSET_4]
    mov [rsp+52], ecx
    shr ecx, 1
    sub eax, ecx
    mov [rsp+44], eax
    mov [rsp+48], ebp
    paint 16384, [r14+12]
    mov ebp, [rsp+60]
    mov [rsp+48], ebp
    paint 16384, ebx
    mov eax, [rsp+THUMB_RADIUS]
    sub ebp, eax
    add [rsp+40], ebp
    mov ecx, [rsp+56]
    sub ecx, eax
    mov [rsp+44], ecx
    add eax, eax
    mov [rsp+48], eax
    mov [rsp+52], eax
    test r15d, 4
    jz .Lthumb
    inset RING_WIDTH, 1
    paint 16384, [r14+20]
    inset RING_WIDTH
.Lthumb:
    paint 16384, [r14+16]
    inset INSET_4
    test r15d, 3
    jz .Ldot
    inset HOVER_GROW, 1
.Ldot:
    paint 16384, ebx
#endif
#if !defined(AUI_SELECT) || defined(AUI_USE_CHECKBOX) || defined(AUI_USE_RADIO)
    jmp .Ldone
.macro choice_paint color
    mov [rsp+92],edi
    mov [rsp+96],esi
    paint [rsp+96],\color
    mov edi,[rsp+92]
    mov esi,[rsp+96]
.endm
.Lchoice:
    rect_copy
    mov edi,[rsp+48]
    cmp edi,[rsp+52]
    cmovg edi,[rsp+52]
    cmp edi,5
    jl .Ldone
    mov esi,edi
    shr esi,2
    cmp ebp,5
    jne 1f
    mov esi,16384
1:  test r15d,4
    jz 2f
    inset RING_WIDTH,1
    choice_paint [r14+20]
    rect_copy
2:  cmp dword ptr [r13+20],0
    jne .Lchecked
    choice_paint ebx
    inset RING_WIDTH
    choice_paint [r14+12]
    jmp .Ldone
.Lchecked:
    choice_paint ebx
#if !defined(AUI_SELECT) || defined(AUI_USE_RADIO)
    cmp ebp,5
    jne 3f
    shr edi,2
    mov [rsp+56],edi
    inset 56
    choice_paint [r14+16]
    jmp .Ldone
3:
#endif
#if !defined(AUI_SELECT) || defined(AUI_USE_CHECKBOX)
    /* Two diagonal runs, joined at one third of the mark width. */
    mov eax,edi
    shr eax,3
    or eax,1
    mov [rsp+48],eax
    mov [rsp+52],eax
    mov edx,edi
    shr edx,2
    add [rsp+40],edx
    shr edi,1
    add [rsp+44],edi
    mov ebp,edi
    shr ebp,2
    mov esi,eax
    shr esi,1
    sub [rsp+40],esi
    sub [rsp+44],esi
    xor ebx,ebx
4:  choice_paint [r14+16]
    inc dword ptr [rsp+40]
    cmp ebx,ebp
    jae 5f
    inc dword ptr [rsp+44]
    jmp 6f
5:  dec dword ptr [rsp+44]
6:  inc ebx
    cmp ebx,edi
    jle 4b
#endif
#endif
.Ldone:
end_aui aui_paint_dpi
