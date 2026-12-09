/* Linux eventfd, independent of any display. */
#include "../abi.inc"
function aui_wake_open
    mov w0, 0
    mov w1, 0x800
    movk w1, 8, lsl 16          /* EFD_CLOEXEC | EFD_NONBLOCK */
    b eventfd
endfunc aui_wake_open

.macro wake_io name,send
    function \name
    stp x19, x30, [sp, -32]!
    mov w19, w0
1:  mov w0, w19
.if \send
    mov x1, 1
    bl eventfd_write
.else
    add x1, sp, 16
    bl eventfd_read
.endif
    cbz w0, 2f
    bl __errno_location
    ldr w0, [x0]
    cmp w0, 4                   /* EINTR */
    b.eq 1b
    cmp w0, 11                  /* EAGAIN */
    csetm w0, ne
    b 3f
2:  mov w0, 1
3:  ldp x19, x30, [sp], 32
    ret
    endfunc \name
.endm
wake_io aui_wake_signal,1
wake_io aui_wake_take,0

function aui_wake_close
    /* No retry. Linux may reuse the descriptor before close returns. */
    b close
endfunc aui_wake_close
