OUTPUT_FORMAT(elf64-x86-64)
OUTPUT_ARCH(i386:x86-64)
ENTRY(_start)

PHDRS {
    text PT_LOAD FLAGS(5);
    rodata PT_LOAD FLAGS(4);
    data PT_LOAD FLAGS(6);
}

SECTIONS {
    . = 0xffffffff80000000;
    __kernel_image_start = .;
    .text ALIGN(4096) : { *(.text .text.*) } :text
    . = ALIGN(4096);
    __kernel_rodata_start = .;
    .rodata ALIGN(4096) : { *(.rodata .rodata.*) } :rodata
    . = ALIGN(4096);
    __kernel_data_start = .;
    .data ALIGN(4096) : {
        KEEP(*(.limine_requests_start))
        KEEP(*(.limine_requests))
        KEEP(*(.limine_requests_end))
        *(.data .data.*)
    } :data
    .init_array : { *(.init_array .init_array.*) } :data
    ASSERT(SIZEOF(.init_array) == 0, "El kernel no ejecuta constructores globales")
    .bss ALIGN(16) (NOLOAD) : {
        __bss_start = .;
        *(.bss .bss.* COMMON)
        __bss_end = .;
    } :data
    . = ALIGN(4096);
    __kernel_image_end = .;
    /DISCARD/ : { *(.eh_frame*) *(.comment) *(.note*) }
}
