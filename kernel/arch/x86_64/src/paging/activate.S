.section .text
.global activate_memory
.type activate_memory, @function
activate_memory:
    cli
    cld
    /* No leer ni volver a la pila antigua después de cargar CR3. */
    mov %cr4, %rax
    mov %rax, %rcx
    and $-129, %rcx
    mov %rcx, %cr4
    mov %rdi, %cr3
    mov %rax, %cr4
    mov %rsi, %rsp
    xor %rbp, %rbp
    call *%rdx
1:
    cli
    hlt
    jmp 1b
.global trigger_unmapped_read
trigger_unmapped_read:
    mov 0, %rax
    ret
.section .note.GNU-stack,"",@progbits
