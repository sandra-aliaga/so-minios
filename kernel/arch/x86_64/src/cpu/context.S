.section .text
.global switch_context
.type switch_context, @function
switch_context:
    /* System V: preservar los seis registros y la continuación que dejó call. */
    mov (%rsi), %rax
    push %rbx
    push %rbp
    push %r12
    push %r13
    push %r14
    push %r15
    mov %rsp, (%rdi)
    mov %rax, %rsp
    pop %r15
    pop %r14
    pop %r13
    pop %r12
    pop %rbp
    pop %rbx
    ret
.size switch_context, .-switch_context

/* Puente J2: el hook retiene el frame IRQ completo debajo de esta continuación. */
.global switch_irq_context
.type switch_irq_context, @function
.set switch_irq_context, switch_context

.global context_trampoline
.type context_trampoline, @function
context_trampoline:
    /* ret debe dejarnos como una entrada normal de función, con RSP mod 16 = 8. */
    mov %rsp, %rax
    and $15, %eax
    cmp $8, %eax
    jne context_return_trap
    sub $8, %rsp
    mov %r13, %rdi
    call *%r12
    mov %r13, %rdi
    call *%r14
    /* on_exit incumplió el contrato: delegar el diagnóstico en la IDT fatal. */
.global context_return_trap
.type context_return_trap, @function
context_return_trap:
    ud2
.section .note.GNU-stack,"",@progbits
