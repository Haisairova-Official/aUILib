/* Borrow the owning GLib context without changing bridge ownership. */
.intel_syntax noprefix
.section .text.aui_atspi_context,"ax",@progbits
.globl aui_atspi_context
.type aui_atspi_context,@function
aui_atspi_context:
    mov rax,rdi
    test rdi,rdi
    jz 1f
    mov rax,[rdi+8] /* CTX in atspi.inc */
1:  ret
.size aui_atspi_context,.-aui_atspi_context
.section .note.GNU-stack,"",@progbits
