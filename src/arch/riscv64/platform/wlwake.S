/* Linux eventfd, independent of any display. */
#include "../abi.inc"
function aui_wake_open
    li a0, 0
    li a1, 0x80800              /* EFD_CLOEXEC | EFD_NONBLOCK */
    tail eventfd
endfunc aui_wake_open

.macro wake_io name,send
    function \name
    addi sp, sp, -32
    sd ra, 24(sp)
    sd s0, 16(sp)
    mv s0, a0
1:  mv a0, s0
.if \send
    li a1, 1
    call eventfd_write
.else
    mv a1, sp
    call eventfd_read
.endif
    beqz a0, 2f
    call __errno_location
    lw a0, 0(a0)
    li t0, 4                    /* EINTR */
    beq a0, t0, 1b
    addi a0, a0, -11            /* EAGAIN */
    snez a0, a0
    neg a0, a0
    j 3f
2:  li a0, 1
3:  ld s0, 16(sp)
    ld ra, 24(sp)
    addi sp, sp, 32
    ret
    endfunc \name
.endm
wake_io aui_wake_signal,1
wake_io aui_wake_take,0

function aui_wake_close
    /* No retry. Linux may reuse the descriptor before close returns. */
    tail close
endfunc aui_wake_close
