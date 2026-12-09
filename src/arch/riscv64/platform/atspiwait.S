#include "../abi.inc"
function aui_atspi_context
    beqz a0,1f
    ld a0,8(a0) /* CTX in atspi.inc */
1:  ret
endfunc aui_atspi_context
