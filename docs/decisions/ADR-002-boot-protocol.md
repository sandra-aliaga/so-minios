# ADR-002: Contrato de arranque independiente del loader

## Estado

Aceptado. El perfil detallado de arranque y BootInfo v1 están establecidos en ADR-004 por decisión del usuario; su implementación y validación en QEMU están pendientes.

## Contexto

Dos estudiantes desarrollan el bootloader mientras otros desarrollan mecanismos del kernel. Las elecciones del loader no deben bloquear el kernel ni introducir detalles propios en módulos genéricos.

## Decisión

El kernel consume `BootInfo` compartido en `shared/include/minios/boot/`. La ruta de desarrollo o respaldo con Limine convierte sus datos mediante un adaptador. El futuro loader UEFI propio entrega el mismo contrato. Definir campos, opcionales, interpretación de direcciones, regiones reservadas, vida útil y estado de entrada en [boot_protocol.md](../boot/boot_protocol.md) y [bootloader_kernel_contract.md](../boot/bootloader_kernel_contract.md).

## Alternativas consideradas

Depender directamente de Limine facilita el inicio, pero liga el código genérico a un loader. Esperar al loader propio impide avanzar por separado. Mantener contratos de entrada distintos duplica supuestos.

## Consecuencias

Los adaptadores se encargan de traducción y validación. Ambas rutas deben cumplir el ABI, HHDM, carga ELF y propiedad acordados en [ADR-004](ADR-004-academic-boot-profile.md). Las aserciones locales validan el formato, pero no el estado real de CPU ni el comportamiento del loader.
