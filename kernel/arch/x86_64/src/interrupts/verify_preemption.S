.section .text
.global verify_preempted_registers
.type verify_preempted_registers, @function
verify_preempted_registers:
    /* Sin yield ni hlt: otra tarea debe ejecutarse para escribir la bandera. */
    push %rbx
    push %rbp
    push %r12
    push %r13
    push %r14
    push %r15
    push %rdi
    mov $100, %rax
    mov $101, %rbx
    mov $102, %rcx
    mov $103, %rdx
    mov $104, %rbp
    mov $105, %rsi
    mov $107, %r8
    mov $108, %r9
    mov $109, %r10
    mov $110, %r11
    mov $111, %r12
    mov $112, %r13
    mov $113, %r14
    mov $114, %r15
1:
    testb $1, (%rdi)
    jnz 2f
    stc
    pause
    jnc 3f
    jmp 1b
2:
    cmp $100, %rax
    jne 3f
    cmp $101, %rbx
    jne 3f
    cmp $102, %rcx
    jne 3f
    cmp $103, %rdx
    jne 3f
    cmp $104, %rbp
    jne 3f
    cmp $105, %rsi
    jne 3f
    cmp (%rsp), %rdi
    jne 3f
    cmp $107, %r8
    jne 3f
    cmp $108, %r9
    jne 3f
    cmp $109, %r10
    jne 3f
    cmp $110, %r11
    jne 3f
    cmp $111, %r12
    jne 3f
    cmp $112, %r13
    jne 3f
    cmp $113, %r14
    jne 3f
    cmp $114, %r15
    jne 3f
    mov $1, %eax
    jmp 4f
3:
    xor %eax, %eax
4:
    add $8, %rsp
    pop %r15
    pop %r14
    pop %r13
    pop %r12
    pop %rbp
    pop %rbx
    ret
.size verify_preempted_registers, .-verify_preempted_registers
.section .note.GNU-stack,"",@progbits
