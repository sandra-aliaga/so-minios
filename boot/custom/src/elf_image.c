#include <minios/boot_custom/elf_image.h>

// TODO(D1, issue #42, Boot-A): implementar apertura por Simple File System,
// validación de cabecera y program headers, reserva contigua alineada a 4096,
// copia de cada PT_LOAD y comprobación de que el area sin archivo queda en cero.
// Hasta entonces el loader se detiene aquí con un diagnóstico explícito, en vez
// de entregar al kernel una imagen a medio cargar.
LoaderStatus load_kernel_image(EfiSystemTable* table, EfiHandle image_handle, KernelImage* result) {
    (void)table;
    (void)image_handle;
    (void)result;
    return kLoaderNotImplemented;
}
