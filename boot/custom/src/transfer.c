#include <minios/boot_custom/transfer.h>

// TODO(D2, issue #43, Boot-B): implementar tablas de cuatro niveles con los
// permisos de cada segmento, HHDM con offset propio, pila de 16 KiB o mas,
// BootInfo y mapa normalizado con sus reservas, ExitBootServices con reintento
// si cambia el MapKey, y el salto a la entrada con RDI, IF=0 y DF=0.
// El contrato esta en docs/boot/bootloader_kernel_contract.md.
LoaderStatus transfer_to_kernel(EfiSystemTable* table, EfiHandle image_handle,
                                const KernelImage* image) {
    (void)table;
    (void)image_handle;
    (void)image;
    return kLoaderNotImplemented;
}
