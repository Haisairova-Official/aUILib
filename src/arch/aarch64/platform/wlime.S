/* Wayland text-input-v3. The input method owns its candidate UI. */
#include "../abi.inc"
#include "../../../platform/wlstate.inc"
#include "../../../platform/wlime.inc"
#include "../../common/platform/imefields.inc"

/* x19=window, x20=window+IME, stack bytes 0..39 are either an AuiImeState
 * snapshot or up to four 8-byte Wayland argument slots. */
.macro save_ime
    sub sp, sp, 112
    stp x19, x20, [sp, 48]
    stp x21, x22, [sp, 64]
    stp x23, x24, [sp, 80]
    stp x25, x30, [sp, 96]
    mov x19, x0
    mov x20, IME
    add x20, x0, x20
.endm
.macro restore_ime
    ldp x19, x20, [sp, 48]
    ldp x21, x22, [sp, 64]
    ldp x23, x24, [sp, 80]
    ldp x25, x30, [sp, 96]
    add sp, sp, 112
    ret
.endm
.macro req op,new=0,drop=0
    mov w1, \op
.if !\new
    mov x2, 0
.endif
    mov w3, 1
    mov w4, \drop
    mov x5, sp
    bl wl_proxy_marshal_array_flags
.endm
.macro input_req op
    ldr x0, [x20, INPUT]
    req \op
.endm
.macro take field
    ldr x0, [x20, \field]
    str xzr, [x20, \field]
.endm
.macro address dst,sym
    adrp \dst, \sym
    add \dst, \dst, :lo12:\sym
.endm

internal aui_ime_global
    ldr x4, [x0, IME+MANAGER]
    cbnz x4, .Lret
    ldrb w4, [x2]
    cmp w4, 'z'
    b.ne .Lret
    save_ime
    mov w21, w1
    mov x0, x2
    address x22, .Lzwp_text_input_manager_v3
    ldr x1, [x22]
    bl strcmp
    cbnz w0, 1f
    ldr x0, [x19, REG]
    mov x2, x22
    ldr x3, [x2]
    stp x21, x3, [sp]
    mov x4, 1
    stp x4, xzr, [sp, 16]
    req 0,1
    str x0, [x20, MANAGER]
    str w21, [x20, MANAGER_ID]
    mov x0, x19
    bl aui_ime_attach
1:  restore_ime
.Lret:
    ret

internal aui_ime_attach
    ldr x1, [x0, IME+MANAGER]
    cbz x1, .Lret
    ldr x2, [x0, IME+INPUT]
    cbnz x2, .Lret
    ldr x3, [x0, SEAT]
    cbz x3, .Lret
    save_ime
    stp xzr, x3, [sp]
    mov x0, x1
    address x2, .Lzwp_text_input_v3
    req 1,1
    str x0, [x20, INPUT]
    cbz x0, 1f
    address x1, .Llistener
    mov x2, x19
    bl wl_proxy_add_listener
1:  restore_ime

.Ldiscard:
    save_ime
    str wzr, [x20, INVALID_BATCH]
    take COMMIT
    bl free
    take PREEDIT
    bl free
    stp xzr, xzr, [x20, CUR_BEGIN]
    restore_ime

internal aui_ime_remove
    ldr w2, [x0, IME+MANAGER_ID]
    cmp w1, w2
    b.eq 1f
    ldr w2, [x0, SEAT_ID]
    cmp w1, w2
    b.ne .Lret
    mov w1, 0
    b .Ldrop
1:  mov w1, 1
    b .Ldrop
internal aui_ime_dispose
    mov w1, 2
.Ldrop:
    save_ime
    mov w21, w1
    cmp w21, 2
    b.eq 1f
    bl .Lleave
    b 2f
1:  bl .Ldiscard
2:  str wzr, [x20, FIELD]
    take STATE
    bl free
    take INPUT
    cbz x0, 3f
    req 0,0,1
3:  str wzr, [x20, COUNT]
    str wzr, [x20, MIN_SERIAL]
    cbz w21, 4f
    str wzr, [x20, MANAGER_ID]
    take MANAGER
    cbz x0, 4f
    req 0,0,1
4:  restore_ime

.Lenter:
    ldr x3, [x0, SURF]
    cmp x2, x3
    b.ne .Lret
    mov w1, 1
    str w1, [x0, IME+ENTERED]
    b aui_ime_rescale
.LsurfaceLeave:
#ifdef AUI_PLATFORM_WLGROUP
    ldr x3, [x0, SURF]
    cmp x2, x3
    b.ne .Lret
#endif
.Lleave:
    str wzr, [x0, IME+ENTERED]
    mov w1, 0
.Ldisable:
    save_ime
    mov w21, w1
    str xzr, [x20, HOLD]
    bl .Ldiscard
    ldr w1, [x20, ENABLED]
    cbz w1, 1f
    str wzr, [x20, ENABLED]
    mov x0, x19
    ldr w1, [x20, COUNT]
    bl .Lpublish
    cbz w21, 2f
    input_req 2
    input_req 7
    ldr w1, [x20, COUNT]
    add w1, w1, 1
    str w1, [x20, COUNT]
2:  ldr w1, [x20, COUNT]
    add w1, w1, 1
    str w1, [x20, MIN_SERIAL]
1:  restore_ime

function aui_ime_focus
    save_ime
    cbz x19, .Lbad
    ldr x2, [x20, INPUT]
    cbz x2, .Lmissing
    cbz x1, .Loff
    mov x21, x1
    ldp w2, w3, [x21, 32]
    cmp w2, 0
    b.le .Lbad
    cmp w3, 3
    b.hi .Lbad
    ldp w2, w3, [x21, 24]
    orr w2, w2, w3
    tbnz w2, 31, .Lbad
    ldr x22, [x21]
    cbz x22, .Lbad
    mov x0, x22
    bl aui_utf8_length
    tbnz w0, 31, .Lbad
    mov w23, w0
    ldp w24, w25, [x21, 8]
    cmp w24, w23
    b.hi .Lbad
    cmp w25, w23
    b.hi .Lbad
    ldrb w1, [x22, x24]
    and w1, w1, 192
    cmp w1, 128
    b.eq .Lbad
    ldrb w1, [x22, x25]
    and w1, w1, 192
    cmp w1, 128
    b.eq .Lbad
    str xzr, [sp]
    stp w24, w25, [sp, 8]
    ldp x1, x2, [x21, 16]
    stp x1, x2, [sp, 16]
    ldr x1, [x21, 32]
    str x1, [sp, 32]
    tbnz x1, 32, .Lsave

    /* Trim the surrounding text to 4000 bytes, keeping both endpoints
     * and moving each edge inwards to a complete UTF-8 boundary. */
    cmp w24, w25
    csel w1, w24, w25, lo
    csel w2, w24, w25, hi
    sub w3, w2, w1
    cmp w3, 4000
    b.hi .Lsave
    mov w4, 4000
    sub w3, w4, w3
    subs w1, w1, w3, lsr 1
    csel w1, w1, wzr, pl
    add w2, w1, 4000
    cmp w2, w23
    b.ls 1f
    mov w2, w23
    subs w1, w2, 4000
    csel w1, w1, wzr, pl
1:  ldrb w3, [x22, x1]
    and w3, w3, 192
    cmp w3, 128
    b.ne 2f
    add w1, w1, 1
    b 1b
2:  ldrb w3, [x22, x2]
    and w3, w3, 192
    cmp w3, 128
    b.ne 3f
    sub w2, w2, 1
    b 2b
3:  sub w24, w24, w1
    sub w25, w25, w1
    stp w24, w25, [sp, 8]
    add x0, x22, x1
    sub w1, w2, w1
    bl strndup
    cbz x0, .Lbad
    str x0, [sp]
.Lsave:
    ldr x1, [sp, 32]
    ldr x2, [x20, FIELD]
    eor x1, x1, x2
    tst x1, 0x1ffffffff
    b.ne .Lswitch
    ldr x1, [sp]
    ldr x2, [x20, STATE]
    cmp x1, 0
    cset w1, eq
    cmp x2, 0
    cset w2, eq
    cmp w1, w2
    b.eq .Lcopy
.Lswitch:
    mov x0, x19
    mov w1, 1
    bl .Ldisable
.Lcopy:
    ldr x0, [x20, STATE]
    bl free
    ldp x1, x2, [sp]
    ldp x3, x4, [sp, 16]
    ldr x5, [sp, 32]
    stp x1, x2, [x20, STATE]
    stp x3, x4, [x20, STATE+16]
    str x5, [x20, FIELD]
    mov x0, x19
    bl aui_ime_rescale
    b .Lsuccess
.Loff:
    mov w1, 1
    bl .Ldisable
    take STATE
    bl free
    str wzr, [x20, FIELD]
.Lsuccess:
    mov w0, 1
    b .Lreturn
.Lmissing:
    mov w0, 0
    b .Lreturn
.Lbad:
    mov w0, -1
.Lreturn:
    restore_ime
endfunc aui_ime_focus
.text

internal aui_ime_rescale
    ldr w1, [x0, IME+ENTERED]
    cbz w1, .Lret
    ldr w1, [x0, IME+FIELD]
    cbz w1, .Lret
    mov w1, 1
    str w1, [x0, IME+DIRTY]
    ldr w1, [x0, IME+HOLD]
    cbnz w1, .Lret
    save_ime
    str wzr, [x20, DIRTY]
    ldr w1, [x20, ENABLED]
    cbnz w1, 1f
    mov w1, 1
    str w1, [x20, ENABLED]
    input_req 1
1:  ldr w1, [x20, FLAGS]
    tbz w1, 1, 2f
    bic w1, w1, 2
    str w1, [x20, FLAGS]
    mov w1, 1
    str x1, [sp]
    input_req 4
2:  ldr x0, [x20, STATE]
    cbz x0, 3f
    ldp w1, w2, [x20, STATE+8]
    stp x0, x1, [sp]
    str x2, [sp, 16]
    input_req 3
3:  ldr w1, [x20, FLAGS]
    cmp w1, 0
    mov x1, 192
    mov x2, 8
    csel x1, x1, xzr, ne
    csel x2, x2, xzr, ne
    stp x1, x2, [sp]
    input_req 5
    mov x1, 0
    ldr w2, [x19, SCALE]
    add x3, x20, STATE+16
    mov x4, 120
4:  ldrsw x5, [x3, x1, lsl 2]
    mul x5, x5, x4
    sdiv x5, x5, x2
    cmp x1, 2
    b.lo 5f
    cmp w5, 0
    cinc w5, w5, eq
5:  str x5, [sp, x1, lsl 3]
    add x1, x1, 1
    cmp x1, 4
    b.lo 4b
    input_req 6
    input_req 7
    ldr w1, [x20, COUNT]
    add w1, w1, 1
    str w1, [x20, COUNT]
    restore_ime

.Lpreedit:
    str w3, [x0, IME+CUR_BEGIN]
    str w4, [x0, IME+CUR_END]
    mov x1, IME+PREEDIT
    b .Lstring
.Lcommit:
    mov x1, IME+COMMIT
.Lstring:
    save_ime
    add x21, x0, x1
    mov x22, x2
    ldr x0, [x21]
    str xzr, [x21]
    bl free
    cbz x22, 1f
    mov x0, x22
    bl aui_utf8_length
    cmp w0, 4000
    b.hi .LstringFail
    mov x0, x22
    bl strdup
    cbz x0, .LstringFail
    str x0, [x21]
    b 1f
.LstringFail:
    mov w1, 1
    str w1, [x20, INVALID_BATCH]
1:  restore_ime
.Ldelete:
    str w2, [x0, IME+DELETE]
    str w3, [x0, IME+DELETE+4]
    ret
.Ldone:
    save_ime
    mov w21, w2
    ldr w3, [x20, ENABLED]
    cbz w3, .Lclear
    ldr w3, [x20, MIN_SERIAL]
    sub w3, w21, w3
    tbnz w3, 31, .Lclear
    ldr w3, [x20, COUNT]
    cmp w21, w3
    cset w3, ne
    str w3, [x20, HOLD]
    ldr w3, [x20, INVALID_BATCH]
    cbnz w3, .LfailedBatch
    mov w1, w21
    bl .Lpublish
    b .Lclear
.LfailedBatch:
    mov w1, 10
    bl aui_queue_event
.Lclear:
    mov x0, x19
    bl .Ldiscard
    ldr w3, [x20, DIRTY]
    cbz w3, 1f
    mov x0, x19
    bl aui_ime_rescale
1:  restore_ime

/* One allocation owns AuiImeBatch followed by two NUL-terminated strings. */
.Lpublish:
    save_ime
    mov w21, w1
    mov x22, 0
    mov x23, 0
    ldr x0, [x20, COMMIT]
    cbz x0, 1f
    bl strlen
    mov x22, x0
1:  ldr x0, [x20, PREEDIT]
    cbz x0, 2f
    bl strlen
    mov x23, x0
2:
#ifdef AUI_PLATFORM_WLREPEAT
    str w23, [x19, R_COMPOSING]
    cbz w23, 3f
    str xzr, [x19, WAIT_BASE]
3:
#endif
    add x24, x22, x23
    add x24, x24, 34
    add x0, x24, 8
    mov x1, 1
    bl calloc
    cbz x0, 5f
    mov x25, x0
    str x24, [x25]
    ldr w1, [x20, FIELD]
    str w1, [x25, 8]
    ldp w1, w2, [x20, DELETE]
    stp w1, w2, [x25, 12]
    ldp w1, w2, [x20, CUR_BEGIN]
    stp w1, w2, [x25, 20]
    stp w22, w23, [x25, 28]
    str w21, [x25, 36]
    cbz x22, 4f
    add x0, x25, 40
    ldr x1, [x20, COMMIT]
    mov x2, x22
    bl memcpy
4:  cbz x23, 6f
    add x0, x25, 41
    add x0, x0, x22
    ldr x1, [x20, PREEDIT]
    mov x2, x23
    bl memcpy
6:  mov x0, x19
    mov w1, 11
    mov x2, x25
    bl aui_packet_push
    b 7f
5:  mov x0, x19
    mov w1, 10
    bl aui_queue_event
7:  restore_ime
