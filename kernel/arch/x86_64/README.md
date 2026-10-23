# Soporte de arquitectura

A1: entradas Assembly, adaptación Limine, puertos, parada y diagnóstico fatal mínimo de excepciones implementados. A2 añade GDT/TSS/IST propias, IRQ PIC y PIT; J1 añade tablas de páginas propias; A3 implementa preparación y cambio cooperativo de contextos de kernel. J2 añade un hook posterior al EOI y el puente explícito de suspensión con frame IRQ retenido; consultar ADR-009. Consultar [A3_RUNBOOK.md](../../../docs/boot/A3_RUNBOOK.md).

## Propósito

Soporte de x86-64 para el kernel monolítico modular de MiniOS.

## Responsabilidades

Configuración de CPU, GDT/IDT, rutinas de entrada de interrupciones, instrucciones de paginación, E/S por puertos, transición de arranque y cambio de contexto.

## Fuera de su alcance

Políticas genéricas de planificación, propiedad de los procesos, semántica del sistema de archivos y comandos del monitor.

## API pública

El contrato define la entrada Assembly `_start` y el puente System V a `kernel_entry`; io.hpp, cpu.hpp y early_exceptions.hpp ofrecen las operaciones usadas por A1. Añadir declaraciones acotadas en `include/minios/arch/x86_64` cuando la fase 1 las necesite.

## Dependencias

Contrato compartido `BootInfo` en la frontera de arranque. Los módulos superiores consumen los servicios de arquitectura mediante interfaces públicas.

## Estado bajo su responsabilidad

Futuras tablas de descriptores, estado por CPU, encaminamiento de interrupciones y estructuras de paginación específicas de la arquitectura.

## Invariantes

Todas las instrucciones x86-64 y los detalles de registros de hardware permanecen aquí. Los módulos genéricos no pueden asumir un controlador de interrupciones concreto.

## Modelo de concurrencia

Las futuras APIs deben distinguir estado por CPU y compartido, enmascaramiento de interrupciones, bloqueos exigidos al llamador y restricciones de espera antes de usarse.

## Métricas expuestas

Ninguna todavía. Los futuros contadores de CPU e interrupciones deben exportarse mediante instantáneas.

## Comportamiento ante errores

El estado de arranque inválido y las excepciones irrecuperables deben usar el mecanismo central de pánico cuando exista. Las excepciones recuperables necesitan resultados explícitos.

## Cómo ampliar el módulo

Ubicar los detalles de hardware en `cpu`, `gdt`, `interrupts`, `paging` o `boot`; documentar las precondiciones de cada interfaz pública.

## Trabajo futuro

Transición de entrada al kernel, inicialización de CPU, interrupciones, integración del temporizador y cambio de contexto.

## Arranque y frontera del adaptador

El adaptador de boot actúa como orquestador de entrada: traduce Limine y llama a inicialización/validación públicas de core. Las operaciones generales de CPU e IDT no importan core ni drivers; reciben un callback de diagnóstico. A2 reemplaza GDT/IDT; J1 reemplaza también tablas de páginas y pila principal antes de recuperar las reservas temporales. El [runbook A1](../../../docs/boot/A1_RUNBOOK.md) explica entrada, pila y límites de handlers sin TSS/IST.

A2 se explica en [ADR-006](../../../docs/decisions/ADR-006-a2-interrupts-and-timer.md) y su [runbook](../../../docs/boot/A2_RUNBOOK.md).

J1 usa `paging.hpp` y callbacks de proveedor conectados por core; no importa el bitmap del asignador. Ver [ADR-007](../../../docs/decisions/ADR-007-physical-pages-and-owned-paging.md).

## Entrada de usuario A4

`user_mode.hpp` publica la entrada aislada CPL 3 y el callback de `int 0x80`. Los registros,
pilas, selectores y recuperación de fallos pertenecen a arquitectura; B6 define servicios.
`PagePermissions.user` es false por defecto y el mapeador conserva hojas supervisoras.
Consultar [ADR-010](../../../docs/decisions/ADR-010-user-entry-and-call-abi.md).
