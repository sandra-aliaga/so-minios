# B1/J1: Asignador, paginación y pila propios

## Reproducir

Desde el entorno descrito en [A1_RUNBOOK.md](A1_RUNBOOK.md):

```sh
make check
make test
make format-check lint
make run
```

`make check` ejecuta tres suites host: contrato de arranque, asignador físico y tablas de páginas. `make test` añade comprobación ELF y siete arranques reales QEMU. Logs: `build/smoke/<caso>/serial.log`.

El caso normal imprime estos marcadores, con direcciones y conteos obtenidos de la ejecución:

```text
MINIOS_MEMORY_SWITCH_OK
MINIOS_MEMORY_PERMISSIONS_OK page_bytes=4096 guard=1
MINIOS_BOOT_MEMORY_RECLAIM_OK
MINIOS_PHYSICAL_ALLOCATOR_OK
MINIOS_IRQ_REGISTERS_OK
MINIOS_TIMER_OK ticks=10 hz=100 stopped=1
```

No son capturas ni resultados prefabricados: el test busca esos marcadores en COM1. El kernel usa la pila y tablas propias, sobrescribe las páginas recuperadas y sigue recibiendo ticks. No existen todavía procesos de usuario ni planificación.

## Qué demuestra cada prueba

| Caso | Comportamiento esperado |
|---|---|
| normal | CR3/RSP propios, permisos/guarda, recuperación, asignación real y diez ticks |
| bad_magic | Rechaza identidad BootInfo |
| bad_map | Rechaza memoria de transferencia sin reserva |
| exception | UD2 durante la entrada temprana |
| protection | Selector DS inválido; vector 13 después de recuperar memoria |
| nmi | Vector 2 mediante `int $2`, IST propia después de recuperar memoria |
| page_fault | Lectura de dirección cero no mapeada; vector 14, CR2=0 y RIP |

La NMI es por software, no inyección física. No se provoca doble fallo. Los datos opcionales de framebuffer/RSDP/cadenas tienen conservación implementada, pero Limine actual no los publica y estos recorridos no acreditan esa integración.

## Recorrido del código

```mermaid
flowchart TD
    BOOT["BootInfo validado"] --> COPY["Copiar datos de arranque a Kernel"]
    COPY --> PMM["Bitmap: solo Usable libre"]
    PMM --> TABLES["Asignar y construir cuatro niveles"]
    TABLES --> STACK["Mapear pila propia y guarda"]
    STACK --> SWITCH["Cambiar CR3 y RSP sin retornar"]
    SWITCH --> CHECK["Verificar permisos, alias y pila"]
    CHECK --> CLEAN["Retirar referencias al loader"]
    CLEAN --> RECLAIM["Recuperar y sobrescribir páginas temporales"]
    RECLAIM --> DEMO["Asignar, liberar y probar IRQ/ticks"]
```

- `memory/physical/physical.cpp`: algoritmo puro y estados del bitmap.
- `memory/include/minios/memory/physical.hpp`: resultados, propiedad y métricas.
- `arch/x86_64/src/paging/`: tablas, traducción y transición de CR3/RSP.
- `core/src/memory_boot.cpp`: conecta módulos, conserva datos y decide cuándo recuperar.
- `tests/memory/`: mapas sintéticos y fallos de proveedor, sin ejecutar instrucciones privilegiadas.

## Límites para quien continúe

Leer [ADR-007](../decisions/ADR-007-physical-pages-and-owned-paging.md). RAM bajo 4 GiB, una CPU, IF=0 para operar memoria; página base 4 KiB. El mapa de `boot_snapshot()` es histórico, mientras las métricas del asignador describen propiedad actual. Las tablas y cuatro páginas de pila permanecen asignadas; jamás liberarlas en uso. No usar `discard()` sobre el espacio activo.

La parte de memoria de C0 está concretada aquí; contexto, thread/PCB y transiciones de tareas requieren su acuerdo posterior. B1/J1 deben revisarse antes de Done y antes de considerar A3 integrada.
