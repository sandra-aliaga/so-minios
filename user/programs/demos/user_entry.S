.section .rodata.user_demo,"a",@progbits
.balign 16
.global user_demo_start, user_demo_end, user_demo_good
.global user_probe_null, user_probe_kernel, user_probe_write, user_probe_execute
.global user_probe_privileged, user_probe_ud2, user_probe_bad_stack
user_demo_start:
user_demo_good:
    mov $101, %ebx
    mov $102, %ecx
    mov $104, %ebp
    mov $111, %r11d
    mov $112, %r12d
    mov $113, %r13d
    mov $114, %r14d
    mov $115, %r15d
    mov $1, %edi
    mov $2, %esi
    mov $3, %edx
    mov $4, %r10d
    mov $5, %r8d
    mov $6, %r9d
    xor %eax, %eax
    stc
    std
    int $0x80
    pushfq
    cld
    cmp $21, %rax
    jne user_failed
    testq $1, (%rsp)
    jz user_failed
    testq $0x400, (%rsp)
    jz user_failed
    add $8, %rsp
    cmp $101, %rbx
    jne user_failed
    cmp $102, %rcx
    jne user_failed
    cmp $104, %rbp
    jne user_failed
    cmp $111, %r11
    jne user_failed
    cmp $112, %r12
    jne user_failed
    cmp $113, %r13
    jne user_failed
    cmp $114, %r14
    jne user_failed
    cmp $115, %r15
    jne user_failed
    cmp $1, %rdi
    jne user_failed
    cmp $2, %rsi
    jne user_failed
    cmp $3, %rdx
    jne user_failed
    cmp $4, %r10
    jne user_failed
    cmp $5, %r8
    jne user_failed
    cmp $6, %r9
    jne user_failed
    cmp $0x804000, %rsp
    jne user_failed
    mov %cs, %ax
    cmp $0x33, %ax
    jne user_failed
    mov $255, %eax
    int $0x80
    cmp $-38, %rax
    jne user_failed
    mov $1, %edi
    jmp user_stop
user_failed:
    xor %edi, %edi
user_stop:
    mov $1, %eax
    int $0x80
    ud2
user_probe_null:
    xor %eax, %eax
    mov (%rax), %rax
    jmp user_failed
user_probe_kernel:
    movabs $0xffffffff80000000, %rax
    mov (%rax), %rax
    jmp user_failed
user_probe_write:
    mov $0x400000, %eax
    movb $0x90, (%rax)
    jmp user_failed
user_probe_execute:
    movb $0xc3, -16(%rsp)
    lea -16(%rsp), %rax
    jmp *%rax
user_probe_privileged:
    cli
    jmp user_failed
user_probe_ud2:
    ud2
user_probe_bad_stack:
    movabs $0x800000000000, %rsp
    mov $255, %eax
    int $0x80
    ud2
user_demo_end:
.section .note.GNU-stack,"",@progbits
