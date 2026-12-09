#include "../abi.inc"
function aui_atspi_context
    cbz x0,1f
    ldr x0,[x0,8] /* CTX in atspi.inc */
1:  ret
endfunc aui_atspi_context
