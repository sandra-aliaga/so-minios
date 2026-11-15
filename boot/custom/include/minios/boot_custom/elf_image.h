#pragma once

// Mitad de Boot-A: leer y cargar el ELF del kernel. Implementación en D1 (#42).

#include <minios/boot_custom/loader.h>
#include <minios/boot_custom/uefi.h>

// Abre boot/kernel.elf en el volumen de arranque, valida la imagen, reserva un
// bloque físico contiguo alineado a 4096 y copia los segmentos PT_LOAD. El area
// entre p_filesz y p_memsz queda en cero. No construye tablas ni mapa.
LoaderStatus load_kernel_image(EfiSystemTable* table, EfiHandle image_handle, KernelImage* result);
