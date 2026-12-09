.equ DISPLAY,0
.equ REG,8
.equ COMP,16
.equ SHM,24
.equ WM,32
.equ SEAT,40
.equ VP,48
.equ SCALEM,56
.equ CURM,64
.equ SURF,72
.equ XDG,80
.equ TOP,88
.equ VIEW,96
.equ FRAC,104
.equ PTRDEV,112
.equ KEYDEV,120
.equ CUR,128
.equ XKB,136
.equ ACTIVE,144
.equ WIDTH,152
.equ HEIGHT,156
.equ SCALE,160
.equ CONFIG,164
.equ SERIAL,168
.equ POS,172
.equ MODS,180
.equ GLASS,184
.equ HEAD,188
.equ TAIL,192
.equ CLOSED,196
.equ BLUR,200
.equ SLOTS,256
.equ WAITING,352
.equ QUEUE,368
#if defined(__x86_64__)
.macro fn name
\name:
    push rbx
    push rbp
    push r12
    push r13
    push r14
    push r15
    sub rsp,72
    mov r12,rdi
.endm
.macro done
    add rsp,72
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbp
    pop rbx
    ret
.endm

#endif
/* Two seat ids fit in formerly unused padding. Keep the active seat and
 * first available fallback. All optional memory follows the fixed ring. */
.equ SEAT_ID,356
.equ SPARE_ID,360
.equ SPARE_VERSION,364
.set next_state,QUEUE+4096
#ifdef AUI_PLATFORM_WLPAYLOAD
.equ PAYLOADS,next_state
.equ CURRENT_PACKET,PAYLOADS+128*8
.set next_state,CURRENT_PACKET+8
#endif
#if defined(AUI_PLATFORM_WLDATA) || defined(AUI_PLATFORM_WLREPEAT) || defined(AUI_TEST_WAIT)
#define AUI_HAS_WAIT 1
/* Each wait slot has callback, opaque context, absolute monotonic ms,
 * fd, events and revents. Slot 0 is reserved for repeat, 1..7 for IO. */
.equ WAIT_BASE,next_state
#if defined(AUI_PLATFORM_WLDATA) || defined(AUI_TEST_WAIT)
.equ WAIT_N,8
#else
.equ WAIT_N,1
#endif
.set next_state,next_state+32*WAIT_N
#endif
#ifdef AUI_PLATFORM_WLREPEAT
.equ SEAT_VERSION,next_state
.equ R_RATE,next_state+4
.equ R_DELAY,next_state+8
.equ R_REMAINDER,next_state+12
.equ R_START,next_state+16
.equ R_TICKED,next_state+24
.equ R_COMPOSING,next_state+28
.set next_state,next_state+32
#endif
#ifdef AUI_PLATFORM_WLIME
.equ IME,next_state
.set next_state,next_state+120
#endif
#ifdef AUI_PLATFORM_WLDATA
.equ DATA_MANAGER,next_state
.equ DATA_DEVICE,next_state+8
.equ DATA_PENDING,next_state+16
.equ DATA_ID,next_state+24
.equ DATA_VER,next_state+28
.set next_state,next_state+32
#ifdef AUI_PLATFORM_WLCLIPBOARD
.equ CLIP_OFFER,next_state
.equ CLIP_SOURCE,next_state+8
.equ CLIP_SERIAL,next_state+16
.equ CLIP_READING,next_state+20
.set next_state,next_state+24
#endif
#endif
#ifdef AUI_PLATFORM_WLDND
.equ DRAG_SRC,next_state
.equ DRAG_OFFER,next_state+8
.equ DRAG_INFLIGHT,next_state+16
.equ DRAG_POS,next_state+24
.equ DRAG_MASK,next_state+32
.equ DRAG_FORMAT,next_state+36
.equ DRAG_ACCEPT,next_state+40
.equ DRAG_ENTER_SERIAL,next_state+44
.equ DROP_POS,next_state+48
.equ DROP_FORMAT,next_state+56
.equ DRAG_ACTIVE,next_state+60
.set next_state,next_state+64
#endif
#ifdef AUI_PLATFORM_WLGROUP
/* Edges are intrusive. The parent holds its display until its last child
 * goes away. Byte flags isolate input on each seat listener. */
.equ WG_PARENT,next_state
.equ WG_CHILD,next_state+8
.equ WG_NEXT,next_state+16
.equ WG_RETIRED,next_state+24
.equ WG_POPUP,next_state+25
.equ WG_PTR,next_state+26
.equ WG_KEY,next_state+27
.equ WG_MAPPED,next_state+28
.set next_state,next_state+32
#endif
#ifdef AUI_PLATFORM_WLDECORATION
.equ D_MANAGER,next_state
.equ D_PROTO,next_state+8
.equ D_ID,next_state+16
.equ D_POLICY,next_state+20
.equ D_PENDING,next_state+24
.equ D_APPLIED,next_state+28
.set next_state,next_state+32
#endif
#ifdef AUI_PLATFORM_WLPARENT
.equ WP_EXPORTER,next_state
.equ WP_EXPORTED,next_state+8
.equ WP_IDENTIFIER,next_state+16
.equ WP_GLOBAL,next_state+24
.set next_state,next_state+32
#endif
#ifdef AUI_PLATFORM_WLFRAME
/* Bytes 36..39 are padding in each 48-byte buffer slot. Slot cleanup
 * only releases the proxy and mapping. These bytes belong to the window. */
.equ FRAME_VER,SLOTS+36
.equ FRAME_SENT,FRAME_VER+1
.equ FRAME_NEXT,FRAME_VER+2
.equ FRAME_QUEUED,FRAME_VER+3   /* 1 in ring, 2 lost to RESET */
.equ FRAME_TIME,SLOTS+48+36
.equ FRAME_CB,next_state
.set next_state,next_state+8
#endif
.equ WINDOW_BYTES,next_state
.macro internal name
.hidden \name
.globl \name
\name:
.endm
