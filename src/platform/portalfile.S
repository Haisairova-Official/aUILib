#include "service_abi.inc"
.section .rodata
.Lfile: .asciz "org.freedesktop.portal.FileChooser"
.Lmethod: .asciz "OpenFile"
.hidden aui_portal_begin
.globl aui_portal_choose,aui_portal_uri
enter_service aui_portal_choose
    imm P4,1
#if defined(__x86_64__)
    test edx,edx
    je 1f
#elif defined(__aarch64__)
    cbz w2,1f
#else
    beqz a2,1f
#endif
    imm P4,2
1:  localaddr P2,.Lfile
    localaddr P3,.Lmethod
    invoke aui_portal_begin
    return_service
enter_service aui_portal_uri
    moveq V0,P0
    imm RV,0
    z V0,1f
    getq RV,V0,32
1:  return_service
