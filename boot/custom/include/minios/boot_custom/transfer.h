#pragma once

// Mitad de Boot-B: espacio de direcciones propio y transferencia. D2 (#43).

#include <minios/boot_custom/loader.h>
#include <minios/boot_custom/uefi.h>

// Construye tablas de cuatro niveles con los permisos de cada segmento, el HHDM
// y una pila propia; publica BootInfo y el mapa normalizado, llama a
// ExitBootServices y salta a la entrada del kernel con RDI apuntando a BootInfo.
// No retorna cuando tiene exito: el kernel nunca vuelve al loader.
LoaderStatus transfer_to_kernel(EfiSystemTable* table, EfiHandle image_handle,
                                const KernelImage* image);
