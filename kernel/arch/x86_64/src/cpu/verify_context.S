.section .text
.global verify_context_switch
.type verify_context_switch, @function
verify_context_switch:
    /* Conservar los valores del consumidor antes de instalar patrones de prueba. */
    push %rbx
    push %rbp
    push %r12
    push %r13
    push %r14
    push %r15
    push %rdx
    mov %rdx, %rbx
    lea 1(%rdx), %rbp
    lea 2(%rdx), %r12
    lea 3(%rdx), %r13
    lea 4(%rdx), %r14
    lea 5(%rdx), %r15
    call switch_context
    mov (%rsp), %rax
    cmp %rax, %rbx
    jne 1f
    inc %rax
    cmp %rax, %rbp
    jne 1f
    inc %rax
    cmp %rax, %r12
    jne 1f
    inc %rax
    cmp %rax, %r13
    jne 1f
    inc %rax
    cmp %rax, %r14
    jne 1f
    inc %rax
    cmp %rax, %r15
    jne 1f
    pushfq
    pop %rax
    test $0x600, %eax
    jne 1f
    mov $1, %eax
    jmp 2f
1:
    xor %eax, %eax
2:
    add $8, %rsp
    pop %r15
    pop %r14
    pop %r13
    pop %r12
    pop %rbp
    pop %rbx
    ret
.size verify_context_switch, .-verify_context_switch
.section .note.GNU-stack,"",@progbits
