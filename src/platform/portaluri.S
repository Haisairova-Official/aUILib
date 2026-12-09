#include "service_abi.inc"
.section .rodata
.Luri: .asciz "org.freedesktop.portal.OpenURI"
.Lmethod: .asciz "OpenURI"
.hidden aui_portal_begin
.globl aui_portal_open_uri
enter_service aui_portal_open_uri
    imm P4,0
    localaddr P2,.Luri
    localaddr P3,.Lmethod
    invoke aui_portal_begin
    return_service
