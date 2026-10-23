.section .text
.global enter_user
.type enter_user, @function
enter_user:
    /* La continuacion de CPL 0 permanece en la pila del llamador. */
    push %rbx
    push %rbp
    push %r12
    push %r13
    push %r14
    push %r15
    mov %rsp, user_kernel_return_stack(%rip)
    mov $0x2b, %eax
    mov %ax, %ds
    mov %ax, %es
    pushq $0x2b
    push %rsi
    pushq $0x202
    pushq $0x33
    push %rdi
    xor %eax, %eax
    xor %ebx, %ebx
    xor %ecx, %ecx
    xor %edx, %edx
    xor %ebp, %ebp
    xor %esi, %esi
    xor %edi, %edi
    xor %r8d, %r8d
    xor %r9d, %r9d
    xor %r10d, %r10d
    xor %r11d, %r11d
    xor %r12d, %r12d
    xor %r13d, %r13d
    xor %r14d, %r14d
    xor %r15d, %r15d
    iretq
.size enter_user, .-enter_user
.global leave_user
.type leave_user, @function
leave_user:
    /* Abandonar el frame de usuario y recuperar la continuacion supervisora. */
    cli
    cld
    mov $16, %eax
    mov %ax, %ds
    mov %ax, %es
    mov %ax, %ss
    mov user_kernel_return_stack(%rip), %rsp
    pop %r15
    pop %r14
    pop %r13
    pop %r12
    pop %rbp
    pop %rbx
    ret
.size leave_user, .-leave_user
.global user_call_entry
.type user_call_entry, @function
user_call_entry:
    /* La CPU ya cambio a RSP0; normalizar vector/error antes de guardar registros. */
    pushq $0
    pushq $0x80
    push %rax
    push %rbx
    push %rcx
    push %rdx
    push %rbp
    push %rsi
    push %rdi
    push %r8
    push %r9
    push %r10
    push %r11
    push %r12
    push %r13
    push %r14
    push %r15
    cld
    mov %rsp, %rdi
    mov %rsp, %rbx
    and $-16, %rsp
    call user_call_dispatch
    mov %rbx, %rsp
    pop %r15
    pop %r14
    pop %r13
    pop %r12
    pop %r11
    pop %r10
    pop %r9
    pop %r8
    pop %rdi
    pop %rsi
    pop %rbp
    pop %rdx
    pop %rcx
    pop %rbx
    pop %rax
    add $16, %rsp
    iretq
.size user_call_entry, .-user_call_entry
.section .note.GNU-stack,"",@progbits
