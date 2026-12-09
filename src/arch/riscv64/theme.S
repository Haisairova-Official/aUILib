#include "abi.inc"
#ifndef AUI_THEME_VALUES
#define AUI_THEME_VALUES 0xff65dfc7,0xff85efdb,0xff41bba4,0xff344652,0xffedf7fb,0xff90ffec
#endif
.section .rodata
.p2align 2
.Ltheme:
    .long AUI_THEME_VALUES
function aui_theme
    lla a0, .Ltheme
    ret
endfunc aui_theme
