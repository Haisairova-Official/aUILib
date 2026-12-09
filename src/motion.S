.intel_syntax noprefix
#include "abi.inc"

/* AuiMotion is caller-owned. Evaluate the same curve for every frame rate.
 * Using scalar SSE2 doubles also keeps UINT_MAX durations well-defined. */
#if !defined(AUI_SELECT) || defined(AUI_USE_ANIMATE)
begin_aui aui_animate
    mov r12, ARG1
    mov ebx, ARG2D
    mov r10d, ARG3D
    mov r11d, ARG4D
    xor eax, eax
    test r12, r12
    jz .Lret
    test ebx, ebx
    cmovs ebx, eax
    mov ecx, 1000
    cmp ebx, ecx
    cmovg ebx, ecx
    cmp ebx, [r12+8]
    je .Ladvance
    mov edx, [r12]
    mov [r12+4], edx
    mov [r12+8], ebx
    mov [r12+12], eax
.Ladvance:
    cmp ebx, [r12+4]
    je .Lfinish
    mov ecx, [r12+12]
    add rcx, r10
    cmp rcx, r11
    jae .Lfinish
    mov [r12+12], ecx
    cvtsi2sd xmm0, rcx
    cvtsi2sd xmm1, r11
    divsd xmm0, xmm1
    movapd xmm1, xmm0
    mulsd xmm1, xmm0
    addsd xmm0, xmm0
    mov eax, 3
    cvtsi2sd xmm2, eax
    subsd xmm2, xmm0
    mulsd xmm1, xmm2
    sub ebx, [r12+4]
    cvtsi2sd xmm0, ebx
    mulsd xmm0, xmm1
    cvtsd2si eax, xmm0
    add eax, [r12+4]
    mov [r12], eax
    mov eax, 1
    jmp .Lret
.Lfinish:
    mov [r12], ebx
    mov [r12+4], ebx
    mov [r12+12], r11d
    xor eax, eax
.Lret:
end_aui aui_animate
#endif

/* Two BGRA pixels per iteration. Blend as (dst*(256-w)+src*w+128)/256. */
.macro interpolate op
    \op xmm0, [rdi]
    \op xmm1, [rsi]
    punpcklbw xmm0, xmm5
    punpcklbw xmm1, xmm5
    pmullw xmm0, xmm3
    pmullw xmm1, xmm2
    paddw xmm0, xmm1
    paddw xmm0, xmm4
    psrlw xmm0, 8
    packuswb xmm0, xmm0
    \op [rdi], xmm0
.endm
#if !defined(AUI_SELECT) || defined(AUI_USE_CROSSFADE)
begin_aui aui_crossfade
    mov rdi, ARG1
    mov rsi, ARG2
    mov r10d, ARG3D
    mov eax, ARG4D
    test rdi, rdi
    jz .Lblend_done
    test rsi, rsi
    jz .Lblend_done
    test r10d, r10d
    jle .Lblend_done
    test eax, eax
    jle .Lblend_done
    mov ecx, 256
    cmp eax, ecx
    cmovg eax, ecx
    sub ecx, eax
    movd xmm2, eax
    pshuflw xmm2, xmm2, 0
    punpcklqdq xmm2, xmm2
    movd xmm3, ecx
    pshuflw xmm3, xmm3, 0
    punpcklqdq xmm3, xmm3
    pcmpeqw xmm4, xmm4
    psrlw xmm4, 15
    psllw xmm4, 7
    pxor xmm5, xmm5
    mov ecx, r10d
    shr ecx, 1
    jz .Lblend_tail
.Lblend:
    interpolate movq
    add rdi, 8
    add rsi, 8
    dec ecx
    jnz .Lblend
.Lblend_tail:
    test r10d, 1
    jz .Lblend_done
    interpolate movd
.Lblend_done:
end_aui aui_crossfade
#endif

/* For source-over, Cblack = A*C and Cwhite = A*C + (1-A).
 * Use the minimum RGB difference to absorb rounding and ignore GDI's
 * undefined alpha byte. Four pixels per iteration, with an exact tail. */
.macro recover op
    \op xmm0, [rdi]
    \op xmm1, [rsi]
    psubusb xmm0, xmm1
    por xmm0, xmm5
    movdqa xmm2, xmm0
    psrld xmm2, 8
    pminub xmm0, xmm2
    movdqa xmm2, xmm0
    psrld xmm2, 16
    pminub xmm0, xmm2
    pslld xmm0, 24
    por xmm1, xmm5
    pxor xmm0, xmm1
    \op [rdi], xmm0
.endm
#if !defined(AUI_SELECT) || defined(AUI_USE_MATTE)
begin_aui aui_matte
    mov rdi, ARG1
    mov rsi, ARG2
    mov r10d, ARG3D
    test rdi, rdi
    jz .Lmatte_done
    test rsi, rsi
    jz .Lmatte_done
    test r10d, r10d
    jle .Lmatte_done
    pcmpeqd xmm5, xmm5
    pslld xmm5, 24
    mov ecx, r10d
    shr ecx, 2
    jz .Lmatte_tail
.Lmatte:
    recover movdqu
    add rdi, 16
    add rsi, 16
    dec ecx
    jnz .Lmatte
.Lmatte_tail:
    and r10d, 3
    jz .Lmatte_done
.Ltail:
    recover movd
    add rdi, 4
    add rsi, 4
    dec r10d
    jnz .Ltail
.Lmatte_done:
end_aui aui_matte
#endif
