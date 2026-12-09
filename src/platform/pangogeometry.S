/* Linux LP64, little-endian. Public PangoLayoutLine and PangoLogAttr ABI.
 * V0 layout, V1 next output, V2 UTF-8, V3 log attr, V4 byte, V5 count.
 * Stack: 0 rectangle, 16 iter, 24 cells, 32 capacity, 36 fixed height,
 * 40 line top and height, 48 end of line, 56 start of grapheme. */
#include "service_abi.inc"

.macro before lhs,rhs,to
#if defined(__x86_64__)
    cmp \lhs,\rhs
    jl \to
#elif defined(__aarch64__)
    cmp \lhs,\rhs
    b.lt \to
#else
    blt \lhs,\rhs,\to
#endif
.endm

/* One Unicode scalar in the valid UTF-8 string owned by Pango. */
.macro advance
    plus V3,V3,4
#if defined(__x86_64__)
1:  inc V4
    movzx eax,byte ptr [V2+V4]
    and eax,192
    cmp eax,128
    je 1b
#elif defined(__aarch64__)
1:  add V4,V4,1
    ldrb w8,[V2,V4]
    and w8,w8,192
    cmp w8,128
    b.eq 1b
#else
1:  addi V4,V4,1
    add t0,V2,V4
    lbu t0,0(t0)
    andi t0,t0,192
    li t1,128
    beq t0,t1,1b
#endif
.endm

.globl aui_pango_geometry
enter_service aui_pango_geometry
    z P0,.Lbad
    moveq V0,P0
    moveq V1,P1
    putq V1,SP,24
#if defined(__x86_64__)
    mov [rsp+32],edx
    mov [rsp+36],ecx
    cmp ecx,16384
    ja .Lbad
    test edx,edx
    js .Lbad
    jz .Linit
#elif defined(__aarch64__)
    stp w2,w3,[sp,32]
    cmp w3,16384
    b.hi .Lbad
    tbnz w2,31,.Lbad
    cbz w2,.Linit
#else
    sw a2,32(sp)
    sw a3,36(sp)
    li t0,16384
    bgtu a3,t0,.Lbad
    bltz a2,.Lbad
    beqz a2,.Linit
#endif
    z V1,.Lbad
.Linit:
    invoke pango_layout_get_text
    moveq V2,RV
    moveq P0,V0
    imm P1,0
    invoke pango_layout_get_log_attrs_readonly
    moveq V3,RV
    moveq P0,V0
    invoke pango_layout_get_iter
    putq RV,SP,16
    imm V4,0
    imm V5,0
.Lline:
    getint P3,SP,36
    z P3,.Lnatural
    putint 0,SP,40
#if defined(__x86_64__)
    mov [rsp+44],ecx
#elif defined(__aarch64__)
    str w3,[sp,44]
#else
    sw a3,44(sp)
#endif
    branch .Lbounds
.Lnatural:
    /* Per-run ink and logical boxes can have different baselines. Use
     * the entire line band for hit tests, caret and selection instead. */
    getq P0,SP,16
    plus P1,SP,40
    plus P2,SP,44
    invoke pango_layout_iter_get_line_yrange
#if defined(__x86_64__)
    mov eax,[rsp+40]
    mov edx,[rsp+44]
    add eax,512
    add edx,512
    sar eax,10
    sar edx,10
    sub edx,eax
    mov [rsp+40],eax
    mov [rsp+44],edx
#elif defined(__aarch64__)
    ldp w8,w9,[sp,40]
    add w8,w8,512
    add w9,w9,512
    asr w8,w8,10
    asr w9,w9,10
    sub w9,w9,w8
    stp w8,w9,[sp,40]
#else
    lw t0,40(sp)
    lw t1,44(sp)
    addi t0,t0,512
    addi t1,t1,512
    srai t0,t0,10
    srai t1,t1,10
    sub t1,t1,t0
    sw t0,40(sp)
    sw t1,44(sp)
#endif
.Lbounds:
    getq P0,SP,16
    invoke pango_layout_iter_get_line_readonly
    getint P1,RV,8
    getint P2,RV,12
#if defined(__x86_64__)
    add P2,P1
#else
    add P2,P2,P1
#endif
    putq P2,SP,48
    branch .Lmatch
.Lskip:
    advance
.Lmatch:
    /* A paragraph break can span multiple bytes or multiple scalars
     * (CRLF). It isn't a cell on either side of the paragraph. */
    before V4,P1,.Lskip
.Lcell:
    putq V4,SP,56
    getq P2,SP,48
    before V4,P2,.Ladvance
    branch .Lemit                    /* empty line */
.Ladvance:
    advance
#if defined(__x86_64__)
    test byte ptr [V3],16            /* PangoLogAttr.is_cursor_position */
    jnz .Lemit
#elif defined(__aarch64__)
    ldrb w8,[V3]
    tbnz w8,4,.Lemit
#else
    lbu t0,0(V3)
    andi t0,t0,16
    bnez t0,.Lemit
#endif
    before V4,P2,.Ladvance
.Lemit:
    plus V5,V5,1
    getint P1,SP,32
    before P1,V5,.Lnext
    moveq P0,V0
    getq P1,SP,56
    plus P2,SP,0
    invoke pango_layout_index_to_pos
    /* Round the two edges independently. Negative advances are RTL.
     * Use 32-bit stores because AuiTextCell only requires int alignment. */
#if defined(__x86_64__)
    mov eax,[rsp]
    mov edx,[rsp+8]
    mov edi,[rsp+56]
    mov esi,ebx
    add eax,512
    add edx,eax
    sar eax,10
    sar edx,10
    cmp edx,eax
    jge 1f
    xchg eax,edx
    xchg edi,esi
1:  sub edx,eax
    mov [V1],edi
    mov [V1+4],esi
    mov [V1+8],eax
    mov [V1+16],edx
    mov eax,[rsp+40]
    mov edx,[rsp+44]
    mov [V1+12],eax
    mov [V1+20],edx
#elif defined(__aarch64__)
    ldr w8,[sp]
    ldr w9,[sp,8]
    ldr w10,[sp,56]
    add w8,w8,512
    add w9,w9,w8
    asr w8,w8,10
    asr w9,w9,10
    cmp w9,w8
    csel w11,w10,w23,ge
    csel w12,w23,w10,ge
    csel w13,w8,w9,ge
    sub w9,w9,w8
    cneg w9,w9,lt
    ldp w14,w15,[sp,40]
    stp w11,w12,[V1]
    stp w13,w14,[V1,8]
    stp w9,w15,[V1,16]
#else
    lw t0,0(sp)
    lw t1,8(sp)
    lw t2,56(sp)
    mv t3,V4
    addi t0,t0,512
    add t1,t1,t0
    srai t0,t0,10
    srai t1,t1,10
    bge t1,t0,1f
    mv t4,t0
    mv t0,t1
    mv t1,t4
    mv t3,t2
    mv t2,V4
1:  sub t1,t1,t0
    sw t2,0(V1)
    sw t3,4(V1)
    sw t0,8(V1)
    sw t1,16(V1)
    lw t0,40(sp)
    lw t1,44(sp)
    sw t0,12(V1)
    sw t1,20(V1)
#endif
    plus V1,V1,24
.Lnext:
    getq P2,SP,48
    before V4,P2,.Lcell
    getq P0,SP,16
    invoke pango_layout_iter_next_line
    zero32 .Lfinish
    getint P3,SP,36
    z P3,.Lline
    getq P0,SP,16
    invoke pango_layout_iter_free
    branch .Lbad
.Lfinish:
    getq P0,SP,16
    invoke pango_layout_iter_free
    ifeq V5,1,.Lcount
    getint P1,SP,32
    before P1,V5,.Lcount
    getq P0,SP,24
    moveq P1,V5
    imm P2,24
    localaddr P3,.Lcompare
    invoke qsort
.Lcount:
    moveq RV,V5
    branch .Lout
.Lbad:
    imm RV,-1
.Lout:
    return_service
.size aui_pango_geometry,.-aui_pango_geometry

/* qsort comparator. Pixel ranges are bounded by Pango units / 1024. */
.Lcompare:
#if defined(__x86_64__)
    mov eax,[rdi+12]
    sub eax,[rsi+12]
    jne 1f
    mov eax,[rdi+8]
    sub eax,[rsi+8]
1:  ret
#elif defined(__aarch64__)
    ldr w8,[x0,12]
    ldr w9,[x1,12]
    subs w8,w8,w9
    b.ne 1f
    ldr w8,[x0,8]
    ldr w9,[x1,8]
    sub w8,w8,w9
1:  mov w0,w8
    ret
#else
    lw t0,12(a0)
    lw t1,12(a1)
    bne t0,t1,1f
    lw t0,8(a0)
    lw t1,8(a1)
1:  subw a0,t0,t1
    ret
#endif
