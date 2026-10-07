# Gestión de memoria

B1 implementa asignación/liberación de páginas físicas y métricas. J1 usa tablas y pila propias en QEMU. No hay heap ni espacios virtuales de usuario.

## Propósito

Gestionar la memoria del kernel monolítico modular de MiniOS.

## Responsabilidades

Asignación física, mapeos virtuales, heap, fallos de página y experimentos separados de reemplazo.

## Fuera de su alcance

Política del planificador, presentación de la shell e instrucciones de paginación fuera de `arch/x86_64`.

## API pública

`include/minios/memory/metrics.hpp` define `MemoryMetrics`. `physical.hpp` publica asignador, resultados y métricas; arquitectura ofrece `paging.hpp` para tablas nuevas.

## Dependencias

Mapa de memoria y offset HHDM de BootInfo v1, unidad de 4 KiB y futuras operaciones públicas de paginación de arquitectura. El kernel construirá tablas y asignador propios, sin conservar permanentemente los del loader. No depende del monitor.

## Estado bajo su responsabilidad

Futuros conjuntos de páginas libres y asignadas, metadatos de espacios virtuales, heap, datos de reemplazo y contadores.

## Invariantes

Una página no puede estar libre y asignada a la vez. Las regiones reservadas no se asignan sin liberación explícita. Las políticas de reemplazo no pueden saltarse la propiedad de memoria virtual.

## Modelo de concurrencia

Definir bloqueos del asignador y espacios virtuales, orden, restricciones de IRQ, obligaciones del llamador, recursión de fallos y posibilidad de espera antes de implementar.

## Métricas expuestas

`MemoryMetrics` declara `total_pages`, `free_pages` y `page_faults`; la recopilación física está implementada. Las operaciones requieren serialización por el llamador; actualmente una CPU con IF=0. Proponer contadores de reemplazo cuando exista ese mecanismo.

## Comportamiento ante errores

La falta de memoria es recuperable. Los fallos inválidos del usuario se manejan por proceso; la corrupción del asignador o fallos irrecuperables del kernel pueden provocar pánico.

## Cómo ampliar el módulo

Mantener asignación en `physical`, mapeos en `virtual`, heap en `heap` y experimentos en `replacement`. Añadir APIs en `include/minios/memory` sin exponer metadatos privados.

## Trabajo futuro

Asignador físico, mapeos, heap del kernel, fallos de página y experimentos FIFO y CLOCK.

## Trabajo en paralelo y vista visual

Consultar el [plan del OS](../../docs/OS_WORK_PLAN.md) para responsabilidades y prerrequisitos, y los [diagramas de comportamiento](../../docs/architecture/diagrams.md) para arranque y asignación/mapeo (apartados 2 y 5). Son recorridos esperados, no funcionalidad implementada.
