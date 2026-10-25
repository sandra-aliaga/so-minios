.section .rodata.user_threads,"a",@progbits
.global user_threads_start, user_threads_end, user_threads_first, user_threads_second
user_threads_start:
user_threads_first:
    mov $0x600000, %r12
    movabs $0x123456789abcdef0, %r13
    mov %r13, -16(%rsp)
    movq $1, (%r12)
1:
    cmpq $1, 8(%r12)
    jne 1b
    cmp %r13, -16(%rsp)
    jne 9f
    incq 16(%r12)
    /* El fallo de este thread no debe terminar al segundo ni liberar el PCB. */
    ud2
user_threads_second:
    mov $0x600000, %r12
    movabs $0x0fedcba987654321, %r13
    mov %r13, -16(%rsp)
    cmpq $1, (%r12)
    jne 9f
    movq $1, 8(%r12)
2:
    mov $10, %rax
    int $0x80
    test %rax, %rax
    jz 2b
    cmp %r13, -16(%rsp)
    jne 9f
    cmpq $1, 16(%r12)
    jne 9f
    incq 16(%r12)
    mov 16(%r12), %rdi
    mov $11, %rax
    int $0x80
9:
    mov $99, %rax
    int $0x80
    ud2
user_threads_end:
.section .note.GNU-stack,"",@progbits
