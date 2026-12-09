#include "abi.inc"
#ifndef AUI_MANIFEST_VALUES
#define AUI_MANIFEST_VALUES 0,1,0,1
#endif
#ifdef __APPLE__
.const
#else
.section .rodata
#endif
.p2align 2
.Lmanifest:
    .long AUI_MANIFEST_VALUES
function aui_manifest
#ifdef __APPLE__
    adrp x0, .Lmanifest@PAGE
    add x0, x0, .Lmanifest@PAGEOFF
#else
    adrp x0, .Lmanifest
    add x0, x0, :lo12:.Lmanifest
#endif
    ret
endfunc aui_manifest
