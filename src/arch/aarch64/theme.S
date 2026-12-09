#include "abi.inc"
#ifndef AUI_THEME_VALUES
#define AUI_THEME_VALUES 0xff65dfc7,0xff85efdb,0xff41bba4,0xff344652,0xffedf7fb,0xff90ffec
#endif
#ifdef __APPLE__
.const
#else
.section .rodata
#endif
.p2align 2
.Ltheme:
    .long AUI_THEME_VALUES
function aui_theme
#ifdef __APPLE__
    adrp x0, .Ltheme@PAGE
    add x0, x0, .Ltheme@PAGEOFF
#else
    adrp x0, .Ltheme
    add x0, x0, :lo12:.Ltheme
#endif
    ret
endfunc aui_theme
