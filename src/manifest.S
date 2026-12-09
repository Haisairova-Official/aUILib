/* Per-build read-only application policy. No runtime I/O or JSON parser.
 * Bare assembly builds retain the same defaults as auimanifest.json. */
.intel_syntax noprefix
#ifndef AUI_MANIFEST_VALUES
#define AUI_MANIFEST_VALUES 0, 1, 0, 1
#endif
#ifdef _WIN32
.section .rdata,"dr"
#else
.section .rodata
#endif
.p2align 2
.Lmanifest:
    .long AUI_MANIFEST_VALUES
.text
.globl aui_manifest
#ifndef _WIN32
.type aui_manifest,@function
#endif
aui_manifest:
    lea rax,[rip+.Lmanifest]
    ret
#ifndef _WIN32
.size aui_manifest,.-aui_manifest
.section .note.GNU-stack,"",@progbits
#endif
