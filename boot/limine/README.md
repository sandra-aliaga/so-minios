# Ruta de desarrollo con Limine

Fase 0: no hay fuentes, binarios, adaptador ni imagen de arranque de Limine instalados.

## Propósito

Proporcionar una ruta de desarrollo y respaldo mientras se construye el bootloader UEFI propio.

## Responsabilidades

Traducir datos y estado de máquina de Limine al contrato compartido de entrada del kernel.

## Fuera de su alcance

Exponer estructuras Limine en la API del kernel o implementar subsistemas.

## API pública

Usar `shared/include/minios/boot/boot_info.hpp`. Consultar [boot_protocol.md](../../docs/boot/boot_protocol.md) y [bootloader_kernel_contract.md](../../docs/boot/bootloader_kernel_contract.md). El adaptador `limine_entry` normalizará BootInfo v1, HHDM y reserva de imagen antes de saltar a `_start`. No está implementado.

## Dependencias

Futura versión fijada de Limine y documentación de su protocolo; `BootInfo` compartido. Los módulos genéricos no incluyen headers Limine.

## Estado bajo su responsabilidad

Futura configuración del loader y almacenamiento de transferencia del adaptador; la vida útil cumple el contrato compartido.

## Invariantes

Las respuestas nativas de Limine no entran en módulos genéricos. Ambas rutas producen el mismo contrato normalizado y estado de máquina.

## Modelo de concurrencia

El adaptador trabaja durante el arranque y satisface el estado de CPU, interrupciones y pila antes de entrar al kernel. No hay planificador ni operaciones de espera en esta etapa.

## Métricas expuestas

Ninguna. La identificación es un dato opcional del arranque, no observación de ejecución.

## Comportamiento ante errores

Respuestas obligatorias ausentes o estado incompatible deben impedir la entrada genérica, con diagnósticos útiles cuando haya salida disponible.

## Cómo ampliar el módulo

Documentar versión fijada, origen y licencia, conversión del protocolo y configuración de imagen. Las instrucciones de transición pertenecen a `kernel/arch/x86_64`.

## Trabajo futuro

Elegir y fijar Limine, crear un adaptador pequeño y validar equivalencia con la ruta propia. Fijar versiones compatibles con Entry Point y cobertura HHDM; implementar el toolchain del perfil acordado en ADR-004.
