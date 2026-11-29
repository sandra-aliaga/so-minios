ENTRY(_user_start)
PHDRS { code PT_LOAD FLAGS(5); data PT_LOAD FLAGS(6); }
SECTIONS {
    . = 0x400000;
    .text : { KEEP(*(.text.entry)) *(.text .text.*) } :code
    .rodata : ALIGN(16) { *(.rodata .rodata.*) } :code
    ASSERT(. - 0x400000 <= 4096, "La shell excede la pagina RX del perfil B5")
    . = 0x600000;
    .data : { *(.data .data.*) } :data
    ASSERT(SIZEOF(.data) == 0, "La imagen embebida no carga datos inicializados")
    .bss (NOLOAD) : { *(.bss .bss.* COMMON) } :data
    ASSERT(SIZEOF(.bss) <= 4096, "La shell excede la pagina RW de datos")
    .got : { *(.got .got.* .igot.*) } :data
    ASSERT(SIZEOF(.got) == 0, "La shell no admite GOT")
    .init_array : { *(.init_array* .fini_array* .ctors* .dtors*) } :data
    ASSERT(SIZEOF(.init_array) == 0, "La shell no ejecuta constructores globales")
    /DISCARD/ : { *(.eh_frame* .note* .comment) }
}
