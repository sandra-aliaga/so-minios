.section .text.entry,"ax",@progbits
.global _user_start
.type _user_start, @function
_user_start:
    cld
    mov %cs, %ax
    and $3, %eax
    cmp $3, %eax
    jne 1f
    call shell_main
1:
    ud2
.size _user_start, .-_user_start
.section .note.GNU-stack,"",@progbits
