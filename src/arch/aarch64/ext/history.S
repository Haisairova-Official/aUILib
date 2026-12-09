#include "../abi.inc"
/* x0 ring, x1 active editor, x2 composition, w3 command. x4 staging,
 * x5 selected slot, w6 slot number, w7 capacity. */
.macro snapshot dst, src
    ldur q0,[\src,12]
    stur q0,[\dst,12]
    ldr w10,[\src,12]
    ldr x11,[\src]
    ldr x12,[\dst]
1:  ldrb w13,[x11,x10]
    strb w13,[x12,x10]
    subs w10,w10,1
    b.ge 1b
.endm
function aui_history
    cbz x0,.Lbad
    cbz x1,.Lbad
    cbz x2,.Lbad
    ldr x5,[x0]
    cbz x5,.Lbad
    ldp w7,w6,[x0,8]
    cmp w7,0
    b.le .Lbad
    cmp w6,w7
    b.hs .Lbad
    ldp w8,w9,[x0,16]
    cmp w8,w7
    b.hi .Lbad
    sub w10,w7,w8
    cmp w9,w10
    b.hi .Lbad
    add x4,x5,x7,lsl 5
    ldr w14,[x1,8]
    cmp w14,0
    b.le .Lbad
    ldr w10,[x4,8]
    cmp w10,w14
    b.ne .Lbad
    ldr x10,[x4]
    cbz x10,.Lbad
    ldr x11,[x1]
    cbz x11,.Lbad
    ldr w10,[x1,12]
    cmp w10,w14
    b.hs .Lbad
    ldrb w12,[x11,x10]
    cbnz w12,.Lbad
    ldr w12,[x2,16]
    cmp w12,0
    b.le .Lbad
    ldp w15,w16,[x0,24]
    cmp w16,w12
    b.eq 1f
    cbnz w16,.Lbad
    cmp w3,1
    b.ne .Lbad
1:  cmp w3,2
    cset w16,eq
    cmp w15,w16
    b.ne .Lbad
    cmp w3,1
    b.ne .Lchoose
    stp w3,w12,[x0,24]
    snapshot x4,x1
    b .Lok
.Lchoose:
    cmp w3,3
    b.ne 1f
    cbz w8,.Lbad
    cmp w6,0
    csel w6,w7,w6,eq
    sub w6,w6,1
1:  add x5,x5,x6,lsl 5
    ldr w12,[x5,8]
    cmp w12,w14
    b.ne .Lbad
    ldr x12,[x5]
    cbz x12,.Lbad
    cmp w3,2
    b.ne .Lrestore
    str wzr,[x0,24]
    ldr w12,[x4,12]
    cmp w12,w10
    b.ne .Lrecord
    ldr x12,[x4]
1:  ldrb w13,[x11,x10]
    ldrb w15,[x12,x10]
    cmp w13,w15
    b.ne .Lrecord
    subs w10,w10,1
    b.ge 1b
    b .Lbad
.Lrecord:
    mov w9,0
    b .Lrotate
.Lrestore:
    cmp w3,3
    b.eq 1f
    cmp w3,4
    b.ne .Lbad
    cbz w9,.Lbad
1:  ldr x10,[x2,8]
    adds x10,x10,1
    b.cs .Lbad
    ldr x11,[x2]
    cbz x11,.Lbad
    ldr w13,[x2,20]
    cmp w13,0
    b.le .Lbad
    ldr w13,[x5,12]
    cmp w13,w14
    b.hs .Lbad
    ldrb w13,[x12,x13]
    cbnz w13,.Lbad
    strb wzr,[x11]
    str xzr,[x2,24]
    str wzr,[x2,32]
    str x10,[x2,8]
    snapshot x4,x1
    snapshot x1,x5
.Lrotate:
    ldp q0,q1,[x4]
    ldp q2,q3,[x5]
    stp q0,q1,[x5]
    stp q2,q3,[x4]
    cmp w3,3
    b.ne 1f
    sub w8,w8,1
    add w9,w9,1
    b .Lnext
1:  cmp w3,4
    cinc w9,w9,ne
    sub w9,w9,1
    cmp w8,w7
    cinc w8,w8,lo
    add w6,w6,1
    cmp w6,w7
    csel w6,w6,wzr,lo
.Lnext:
    str w6,[x0,12]
    stp w8,w9,[x0,16]
.Lok:
    mov w0,1
    ret
.Lbad:
    mov w0,0
    ret
endfunc aui_history
