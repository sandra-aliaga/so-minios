.section .text
.extern irq_dispatch
/* La CPU guarda RIP/CS/RFLAGS/RSP/SS; guardar todos los registros generales. */
.macro IRQ number
.global irq_\number
irq_\number:
    pushq $\number
    jmp irq_common
.endm
IRQ 0
IRQ 1
IRQ 2
IRQ 3
IRQ 4
IRQ 5
IRQ 6
IRQ 7
IRQ 8
IRQ 9
IRQ 10
IRQ 11
IRQ 12
IRQ 13
IRQ 14
IRQ 15
irq_common:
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
    mov 120(%rsp), %rdi
    mov %rsp, %rbx
    and $-16, %rsp
    call irq_dispatch
    /* El PIC ya recibió EOI; el frame sigue vivo si el hook suspende esta tarea. */
    mov %rbx, %rdi
    call irq_return_dispatch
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
    add $8, %rsp
    iretq
.section .rodata
.global irq_stubs
.align 8
irq_stubs:
.irp number,0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15
    .quad irq_\number
.endr
.section .note.GNU-stack,"",@progbits
