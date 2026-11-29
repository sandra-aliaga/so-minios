#include <minios/boot_custom/uefi.h>

// Identificadores de los protocolos del firmware que usa el loader. Están en la
// especificación UEFI 2.10; se definen aquí para que las dos mitades no repitan
// las constantes.

const EfiGuid kLoadedImageGuid = {
    0x5b1b31a1, 0x9562, 0x11d2, {0x8e, 0x3f, 0x00, 0xa0, 0xc9, 0x69, 0x72, 0x3b}};

const EfiGuid kSimpleFileSystemGuid = {
    0x964e5b22, 0x6459, 0x11d2, {0x8e, 0x39, 0x00, 0xa0, 0xc9, 0x69, 0x72, 0x3b}};
