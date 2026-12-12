#include <minios/boot_custom/console.h>
#include <minios/boot_custom/elf_image.h>
#include <minios/boot_custom/loader.h>
#include <minios/boot_custom/runtime.h>
#include <minios/boot_custom/transfer.h>
#include <minios/boot_custom/uefi.h>

// Entrada de la aplicación UEFI. El firmware usa la convención x64 de Microsoft,
// distinta de System V: el compilador la aplica por el objetivo de compilación,
// y el puente hacia el kernel pertenece a transfer_to_kernel.

const char* loader_status_text(LoaderStatus status) {
    switch (status) {
    case kLoaderOk:
        return "correcto";
    case kLoaderNotImplemented:
        return "paquete sin implementar";
    case kLoaderNoVolume:
        return "volumen de arranque inaccesible";
    case kLoaderNoKernelFile:
        return "boot/kernel.elf ausente o ilegible";
    case kLoaderBadElf:
        return "imagen ELF invalida para el contrato";
    case kLoaderNoMemory:
        return "el firmware nego una reserva";
    case kLoaderBadContract:
        return "BootInfo incompleto";
    case kLoaderExitBootServices:
        return "ExitBootServices no acepto el mapa";
    default:
        return "motivo desconocido";
    }
}

EfiStatus efi_main(EfiHandle image_handle, EfiSystemTable* table) {
    console_init();
    console_print("\n== Loader UEFI propio de MiniOS ==\n");
    console_print("MINIOS_LOADER_START loader UEFI propio de MiniOS\n");

    KernelImage image;
    memset(&image, 0, sizeof(image));

    LoaderStatus status = load_kernel_image(table, image_handle, &image);
    if (status != kLoaderOk) {
        console_fail(loader_status_text(status));
    }
    console_print("MINIOS_LOADER_ELF segmentos=");
    console_print_dec(image.segment_count);
    console_print(" base=");
    console_print_hex(image.physical_base);
    console_print(" bytes=");
    console_print_dec(image.byte_size);
    console_print(" cero=");
    console_print_dec(image.zeroed_bytes);
    console_print("\n  Kernel cargado: ");
    console_print_dec(image.segment_count);
    console_print(" segmentos, ");
    console_print_dec(image.byte_size / 1024);
    console_print(" KiB en memoria (");
    console_print_dec(image.zeroed_bytes / 1024);
    console_print(" KiB de .bss puestos en cero)\n");

    // Con exito no retorna: el kernel no vuelve al loader.
    status = transfer_to_kernel(table, image_handle, &image);
    console_fail(loader_status_text(status));
}
