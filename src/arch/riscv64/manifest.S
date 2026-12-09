#include "abi.inc"
#ifndef AUI_MANIFEST_VALUES
#define AUI_MANIFEST_VALUES 0,1,0,1
#endif
.section .rodata
.p2align 2
.Lmanifest:
    .long AUI_MANIFEST_VALUES
function aui_manifest
    lla a0, .Lmanifest
    ret
endfunc aui_manifest
