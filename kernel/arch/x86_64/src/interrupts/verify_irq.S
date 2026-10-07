.section .text
.global verify_irq_registers
.type verify_irq_registers, @function
verify_irq_registers:
/* Prueba real: despertar por IRQ con patrones distintos en los 15 registros. */
    push %rbx
    push %rbp
    push %r12
    push %r13
    push %r14
    push %r15
    mov $100, %rax
    mov $101, %rbx
    mov $102, %rcx
    mov $103, %rdx
    mov $104, %rbp
    mov $105, %rsi
    mov $106, %rdi
    mov $107, %r8
    mov $108, %r9
    mov $109, %r10
    mov $110, %r11
    mov $111, %r12
    mov $112, %r13
    mov $113, %r14
    mov $114, %r15
    stc
    sti
    hlt
    cli
    jnc 1f
    cmp $100, %rax
    jne 1f
    cmp $101, %rbx
    jne 1f
    cmp $102, %rcx
    jne 1f
    cmp $103, %rdx
    jne 1f
    cmp $104, %rbp
    jne 1f
    cmp $105, %rsi
    jne 1f
    cmp $106, %rdi
    jne 1f
    cmp $107, %r8
    jne 1f
    cmp $108, %r9
    jne 1f
    cmp $109, %r10
    jne 1f
    cmp $110, %r11
    jne 1f
    cmp $111, %r12
    jne 1f
    cmp $112, %r13
    jne 1f
    cmp $113, %r14
    jne 1f
    cmp $114, %r15
    jne 1f
    mov $1, %eax
    jmp 2f
1:
    xor %eax, %eax
2:
    pop %r15
    pop %r14
    pop %r13
    pop %r12
    pop %rbp
    pop %rbx
    ret
.global trigger_protection_fault
trigger_protection_fault:
    mov $0xdead, %ax
    mov %ax, %ds
    ret
.global trigger_nmi_vector
trigger_nmi_vector:
    int $2
    ret
.section .note.GNU-stack,"",@progbits
