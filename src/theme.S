/* Only the chosen palette is linked. */
.intel_syntax noprefix
#ifndef AUI_THEME_VALUES
#define AUI_THEME_VALUES 0xff65dfc7,0xff85efdb,0xff41bba4,0xff344652,0xffedf7fb,0xff90ffec
#endif
#ifdef _WIN32
.section .rdata,"dr"
#else
.section .rodata
#endif
.p2align 2
.Lpalette:
    .long AUI_THEME_VALUES
.text
.globl aui_theme
#ifndef _WIN32
.type aui_theme,@function
#endif
aui_theme:
    lea rax,[rip+.Lpalette]
    ret
#ifndef _WIN32
.size aui_theme,.-aui_theme
.section .note.GNU-stack,"",@progbits
#endif
