.text
.globl choose_file_with_upper_bits
.type choose_file_with_upper_bits,@function
choose_file_with_upper_bits:
#if defined(__x86_64__)
    movabs $0x100000000,%rdx
    jmp aui_portal_choose@PLT
#elif defined(__aarch64__)
    mov x2,0x100000000
    b aui_portal_choose
#else
    li a2,0
    tail aui_portal_choose
#endif
.section .note.GNU-stack,"",%progbits
