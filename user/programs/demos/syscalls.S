#include <minios/user/service_numbers.h>
.section .rodata.user_syscalls,"a",@progbits
.global user_syscalls_start, user_syscalls_end
.macro clear_args
    xor %edi, %edi
    xor %esi, %esi
    xor %edx, %edx
    xor %r10d, %r10d
    xor %r8d, %r8d
    xor %r9d, %r9d
.endm
.macro invoke number
    mov $\number, %eax
    int $0x80
.endm
user_syscalls_start:
    clear_args
    invoke MINIOS_SYS_PROCESS_ID
    test %rax, %rax
    jle failed
    mov %rax, %r12
    invoke MINIOS_SYS_THREAD_ID
    test %rax, %rax
    jle failed
    mov %rax, %r13
    mov $0x600000, %edi
    mov $112, %esi
    invoke MINIOS_SYS_SYSTEM_INFO
    test %rax, %rax
    jne failed
    mov $0x600000, %rbx
    cmpq $1, (%rbx)
    jne failed
    cmpq $112, 8(%rbx)
    jne failed
    cmpq $1, 40(%rbx)
    jne failed
    cmpq $100, 88(%rbx)
    jne failed
    clear_args
    invoke 999
    cmp $-38, %rax
    jne failed
    mov $1, %r10d
    invoke MINIOS_SYS_THREAD_ID
    cmp $-22, %rax
    jne failed
    clear_args
    mov $7, %edi
    invoke MINIOS_SYS_WRITE
    cmp $-9, %rax
    jne failed
    mov $1, %edi
    mov $257, %edx
    invoke MINIOS_SYS_WRITE
    cmp $-7, %rax
    jne failed
    mov $1, %edx
    invoke MINIOS_SYS_WRITE
    cmp $-14, %rax
    jne failed
    movabs $0xffffffff80000000, %rsi
    invoke MINIOS_SYS_WRITE
    cmp $-14, %rax
    jne failed
    mov $0x600fff, %esi
    mov $2, %edx
    invoke MINIOS_SYS_WRITE
    cmp $-14, %rax
    jne failed
    clear_args
    mov $1, %edi
    invoke MINIOS_SYS_WRITE
    test %rax, %rax
    jne failed
    clear_args
    invoke MINIOS_SYS_READ
    test %rax, %rax
    jne failed
    mov $0x600080, %esi
    mov $1, %edx
    invoke MINIOS_SYS_READ
    cmp $-11, %rax
    jne failed
    lea ready(%rip), %rsi
    mov $(ready_end-ready), %edx
    call write_all
    clear_args
    lea ready(%rip), %rsi
    mov $1, %edx
    invoke MINIOS_SYS_READ
    cmp $-14, %rax
    jne failed
read_again:
    clear_args
    mov $0x600080, %esi
    mov $1, %edx
    invoke MINIOS_SYS_READ
    cmp $-11, %rax
    je read_again
    cmp $1, %rax
    jne failed
    cmpb $'Z', 128(%rbx)
    jne failed
    lea passed(%rip), %rsi
    mov $(passed_end-passed), %edx
    call write_all
    clear_args
    invoke MINIOS_SYS_EXIT
failed:
    ud2
write_all:
    push %r14
    push %r15
    mov %rsi, %r14
    mov %rdx, %r15
write_again:
    clear_args
    mov $1, %edi
    mov %r14, %rsi
    mov %r15, %rdx
    invoke MINIOS_SYS_WRITE
    cmp $-11, %rax
    je write_again
    test %rax, %rax
    jle failed
    cmp %r15, %rax
    ja failed
    add %rax, %r14
    sub %rax, %r15
    jne write_again
    pop %r15
    pop %r14
    ret
ready:
    .ascii "MINIOS_SYSCALL_INPUT_READY\n"
ready_end:
passed:
    .ascii "MINIOS_SYSCALL_USER_OK\n"
passed_end:
user_syscalls_end:
.section .note.GNU-stack,"",@progbits
