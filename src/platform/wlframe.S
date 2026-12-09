/* One outstanding wl_callback per surface. Only a successful request emits
 * damage before the next commit. Buffer ownership stays in wlwindow.S. */
#include "service_abi.inc"
#include "wlstate.inc"
.section .data.rel.ro,"aw"
.balign 8
.Llistener: .quad .Ldone
.hidden aui_queue_event

.section .text.aui_window_slot,"ax"
.globl aui_window_slot
.type aui_window_slot,%function
aui_window_slot:
    z P0,1f
    getq P1,P0,ACTIVE
    z P1,1f
#if defined(__x86_64__)
    lea rax,[rdi+SLOTS]
    cmp rsi,rax
    setne al
    movzx eax,al
#elif defined(__aarch64__)
    add x0,x0,SLOTS
    cmp x1,x0
    cset w0,ne
#else
    addi a0,a0,SLOTS
    sub a0,a0,a1
    snez a0,a0
#endif
    ret
1:  imm RV,-1
    ret
.size aui_window_slot,.-aui_window_slot

.macro frame_state dst,window
#if defined(__x86_64__)
    lea \dst,[\window+FRAME_CB]
#elif defined(__aarch64__)
    mov \dst,FRAME_CB
    add \dst,\window,\dst
#else
    li \dst,FRAME_CB
    add \dst,\window,\dst
#endif
.endm

/* Reject negative origins, empty extents and overflow using 64-bit sums.
 * Save wl_argument slots 1..4. Slot 0 is the frame constructor's new_id. */
.macro axis off
    getint P2,V1,\off
    getint P3,V1,8+\off
    getint P4,V4,28+\off
    putq P2,SP,8+2*\off
    putq P3,SP,24+2*\off
#if defined(__x86_64__)
    test P2,P2
    js .Lreject
    test P3,P3
    jle .Lreject
    add P2,P3
    cmp P2,P4
    jg .Lreject
#elif defined(__aarch64__)
    tbnz P2,63,.Lreject
    cmp P3,0
    b.le .Lreject
    add P2,P2,P3
    cmp P2,P4
    b.gt .Lreject
#else
    bltz P2,.Lreject
    blez P3,.Lreject
    add P2,P2,P3
    bgt P2,P4,.Lreject
#endif
.endm

.globl aui_window_frame
enter_service aui_window_frame
    z P0,.Lreject
    moveq V0,P0
    moveq V1,P1
    getq V4,V0,ACTIVE
    z V4,.Lreject
    plus P2,V0,FRAME_QUEUED
    getbyte P2,P2
    nz P2,.Lreject
    frame_state V3,V0
    getq P2,V3,0
    nz P2,.Lreject
    z V1,.Lrequest
    axis 0
    axis 4
.Lrequest:
    getq P0,V0,SURF
    imm P1,3                         /* wl_surface.frame */
#if defined(__x86_64__)
    mov rdx,[rip+wl_callback_interface@GOTPCREL]
#elif defined(__aarch64__)
    adrp x2,:got:wl_callback_interface
    ldr x2,[x2,:got_lo12:wl_callback_interface]
#else
1:  auipc a2,%got_pcrel_hi(wl_callback_interface)
    ld a2,%pcrel_lo(1b)(a2)
#endif
    imm P3,1
    imm P4,0
    putq P4,SP,0
    plus P5,SP,0
    invoke wl_proxy_marshal_array_flags
    z RV,.Lreject
    moveq V2,RV
    moveq P0,V2
    localaddr P1,.Llistener
    moveq P2,V0
    invoke wl_proxy_add_listener
    nonzero32 .Ldrop
    putq V2,V3,0
    z V1,.Lok
    plus P3,V0,FRAME_VER
    getbyte P3,P3
    ifne P3,4,.Lok                   /* v1..3 use full surface damage */
    getq P0,V0,SURF
    imm P1,9                         /* wl_surface.damage_buffer */
    imm P2,0
    imm P4,0
    plus P5,SP,8
    invoke wl_proxy_marshal_array_flags
#if defined(__x86_64__)
    mov byte ptr [V0+FRAME_SENT],1
#elif defined(__aarch64__)
    mov w8,1
    strb w8,[V0,FRAME_SENT]
#else
    li t0,1
    sb t0,FRAME_SENT(V0)
#endif
.Lok:
    imm RV,1
    branch .Lout
.Ldrop:
    moveq P0,V2
    invoke wl_proxy_destroy
.Lreject:
    imm RV,0
.Lout:
    return_service
.size aui_window_frame,.-aui_window_frame

enter_service .Ldone
    moveq V0,P0
    moveq V1,P2
    frame_state V3,V0
    imm P3,0
    putq P3,V3,0
    moveq P0,P1
    invoke wl_proxy_destroy
    /* Mark completion before insertion. A saturated event ring replaces
     * earlier events with RESET. Poll recovers this one-shot notification. */
#if defined(__x86_64__)
    mov byte ptr [V0+FRAME_QUEUED],1
    mov [V0+FRAME_TIME],r13d
#elif defined(__aarch64__)
    mov w8,1
    strb w8,[V0,FRAME_QUEUED]
    str w20,[V0,FRAME_TIME]
#else
    li t0,1
    sb t0,FRAME_QUEUED(V0)
    sw s1,FRAME_TIME(V0)
#endif
    moveq P0,V0
    imm P1,21
    invoke aui_queue_event
#if defined(__x86_64__)
    mov [rax+16],r13d
#elif defined(__aarch64__)
    str w20,[x0,16]
#else
    sw s1,16(a0)
#endif
    return_service
