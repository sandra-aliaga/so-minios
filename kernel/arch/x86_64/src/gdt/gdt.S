.section .text
.global load_kernel_gdt
.type load_kernel_gdt, @function
load_kernel_gdt:
    lgdt (%rdi)
    pushq $8
    leaq 1f(%rip), %rax
    pushq %rax
    lretq
1:
    mov $16, %ax
    mov %ax, %ds
    mov %ax, %es
    mov %ax, %ss
    mov $24, %ax
    ltr %ax
    ret
.section .note.GNU-stack,"",@progbits
