# Gestión de memoria

B1 implementa asignación/liberación de páginas físicas y métricas. J1 usa tablas y pila propias en QEMU. B5 añade espacios de usuario acotados; no hay heap general.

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

## Espacios de usuario B5

`user_space.hpp` define una imagen integrada de hasta 4096 bytes y capacidad de 1..8 threads.
`UserAddressSpace` posee páginas de código RX en 0x400000, datos compartidos RW/NX en
0x600000 y cuatro páginas de pila RW/NX por slot desde 0x800000, con separación de 64 KiB.
La página anterior y la posterior a cada rango no se mapean. Los datos nuevos se ponen
siempre a cero antes de publicar el espacio. No hay carga ELF ni asignación dinámica.

El proveedor presta acceso estable a páginas y a la raíz supervisora, que debe vivir
más tiempo que los procesos. `PageTables::initialize_user` crea raíz nueva, presta la
mitad alta supervisora y prohíbe modificarla; la mitad baja y sus tablas son propias.
La recuperación omite la mitad alta prestada. La copia del kernel no permite U/S en sus
entradas altas. Arquitectura conserva las operaciones CR3 y el formato de tablas.

Preparar inactivo, con IF=0 y una CPU. `discard` rechaza la raíz activa. La creación
fallida descarta tablas y páginas parciales; solo el PCB, después del último thread y
préstamo, descarta el espacio terminado. Las pilas de usuario se retienen hasta ese punto,
aunque su thread ya haya salido. El rango virtual de un thread no se recicla durante
la vida del PCB. El monitor observa copias de métricas; no posee páginas ni tablas.

## Copias de usuario B6

UserAddressSpace valida rango/overflow, todas las hojas User y Writable cuando corresponda,
antes de copiar. copy_from/copy_to acceden por el proveedor físico del PCB y no modifican
parcialmente un destino si el rango es inválido. Process publica wrappers con ProcessId;
el llamador conserva viva la referencia y serializa con IF=0. El dispatcher limita cada
transferencia a 256 bytes y valida Read antes de consumir entrada. El proveedor debe
mantener acceso estable a sus páginas durante la operación; no hay modificaciones desde NMI.
