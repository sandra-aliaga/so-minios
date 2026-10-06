.section .text
/* El salto recibe RSP alineado a 16; CALL ajusta la entrada System V a 8. */
.global _start
.type _start, @function
_start:
    cli
    cld
    xor %rbp, %rbp
    call kernel_entry
1:
    hlt
    jmp 1b
.size _start, . - _start

.global limine_entry
.type limine_entry, @function
limine_entry:
    cli
    cld
    and $-16, %rsp
    xor %rbp, %rbp
    call limine_bootstrap
2:
    hlt
    jmp 2b
.size limine_entry, . - limine_entry

/* Se abandona la pila nativa: no se retorna a quien invocó este puente. */
.global enter_kernel
.type enter_kernel, @function
enter_kernel:
    cli
    cld
    mov %rsi, %rsp
    xor %rbp, %rbp
    jmp _start
.size enter_kernel, . - enter_kernel
.section .note.GNU-stack,"",@progbits
