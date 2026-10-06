# Bootloader UEFI propio

Fase 0: solo existe la estructura de directorios; no hay aplicación UEFI ni imagen.

## Propósito

Desarrollar una ruta de arranque propia, independiente del kernel.

## Responsabilidades

Cargar el kernel, recopilar datos de plataforma, preparar el estado de entrada documentado y producir `BootInfo`.

## Fuera de su alcance

Inicialización del kernel, gestión de procesos, planificación y estructuras privadas del kernel.

## API pública

Usar `shared/include/minios/boot/boot_info.hpp`. Leer [boot_protocol.md](../../docs/boot/boot_protocol.md) y [bootloader_kernel_contract.md](../../docs/boot/bootloader_kernel_contract.md) antes de implementar. El contrato establece ELF64 estático, HHDM, BootInfo v1 y salto a `_start`; no existe todavía una implementación del loader.

## Dependencias

Contrato compartido y futuro toolchain UEFI elegido explícitamente; nunca headers privados del kernel.

## Estado bajo su responsabilidad

Futuras interacciones con firmware, asignaciones de carga y almacenamiento de datos antes de transferir el control. La vida útil sigue el contrato de arranque.

## Invariantes

El kernel recibe `BootInfo`, no objetos de protocolos UEFI. Mantener compatibles las rutas propia y Limine.

## Modelo de concurrencia

La transferencia es una entrada de una sola dirección. La concurrencia del firmware y el inicio de procesadores siguen el contrato de estado de máquina. No se mantienen bloqueos del kernel al entrar.

## Métricas expuestas

Ninguna. Identificación y datos de plataforma describen el arranque, no medidas de ejecución del kernel.

## Comportamiento ante errores

Informar fallos de carga o preparación antes de entrar al kernel. No entregar datos obligatorios parcialmente válidos.

## Cómo ampliar el módulo

Headers locales en `include` e implementación en `src`. Coordinar cambios del contrato con ambas rutas y `core`.

## Trabajo futuro

Fijar entorno UEFI, implementar carga ELF64, HHDM y transferencia según ADR-004 y probar la misma entrada que la ruta alternativa.
