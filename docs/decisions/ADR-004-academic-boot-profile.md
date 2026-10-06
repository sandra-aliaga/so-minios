# ADR-004: Perfil académico de arranque x86-64

## Estado

Aceptado por el usuario el 2026-10-05 para el contrato inicial. Define decisiones, no acredita una implementación ejecutable.

## Contexto

Dos integrantes desarrollan el OS y otros dos el bootloader. Necesitan un contrato estable y demostraciones que permitan explicar carga, paginación, memoria y transferencia de control. Limine permite avanzar mientras se construye el loader propio.

## Decisión

Usar QEMU q35 con UEFI OVMF y una CPU. El loader propio es una aplicación UEFI; Limine usa también UEFI. Ambos cargan un ELF64 ET_EXEC estático x86-64, sin PIE ni reubicaciones, enlazado desde `0xffffffff80000000`. La imagen tiene reserva física contigua elegida por el loader y registrada en BootInfo.

Usar HHDM con offset comunicado en BootInfo y paginación de cuatro niveles. La unidad inicial de asignación es 4 KiB; las tablas nuevas propias usan esa base, y las tablas heredadas de Limine pueden tener páginas mayores hasta reemplazarlas. El loader salta a `_start` con RDI apuntando a BootInfo en HHDM y pila alineada a 16. Arquitectura llama a `kernel_entry` con System V AMD64. Limine entra antes por su adaptador mediante la solicitud Entry Point.

El kernel implementa asignador físico y tablas propios; recupera memoria temporal solo después de reemplazar todos los objetos vivos. Usar COM1 para diagnóstico inicial. Postergar BIOS, SMP, reubicaciones, servicios runtime UEFI y filesystem de disco.

Mantener kernel monolítico modular. Empezar planificación con Round Robin y preparar comparaciones FCFS/Lottery después de tener cambio de contexto correcto; esta política pertenece al OS, no a BootInfo. Las demos deben cubrir carga y `.bss`, reservas, fallos de página, recuperación segura y mismo ELF por ambas rutas.

## Alternativas consideradas

- Mantener identidad obligatoria exige trabajo extra al adaptar Limine y no resuelve por sí solo el acceso del kernel situado en direcciones virtuales altas a memoria física.
- Fijar dirección física simplifica un ejemplo, pero acopla ambos loaders a la disponibilidad de un rango concreto.
- PIE, reubicaciones, SMP y runtime UEFI amplían el alcance sin ser necesarios para las primeras demostraciones.
- Conservar indefinidamente asignador y tablas del loader reduce el aprendizaje del equipo del kernel.
- Bloquear el OS hasta terminar el loader propio impide el trabajo paralelo.

## Consecuencias

BootInfo v1 pasa de la propuesta no implementada de 104 bytes a 128: añade direct_map_offset, kernel_physical_base y kernel_byte_size. El header compartido y las aserciones de ABI son la referencia. No hay consumidores ejecutables de la propuesta anterior; futuros cambios incompatibles requieren nueva versión.

Las reglas de segmentos, direcciones, permisos, pila y recuperación se especifican en [el contrato](../boot/bootloader_kernel_contract.md) y [el protocolo](../boot/boot_protocol.md). El linker, el toolchain, la adquisición/versionado de Limine y OVMF y las demos siguen por implementar; las decisiones de perfil ya están tomadas. Las comprobaciones locales verifican layout e incluyen cada header, pero no demuestran arranque.
