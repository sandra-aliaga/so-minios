# ADR-007: Páginas físicas y entorno de memoria propio

## Estado

Aceptado e integrado mediante PR #24 para B1/J1. Concreta la parte de memoria de C0; los contratos de tareas y contextos siguen pendientes y C0 no se declara completo.

## Decisión

Usar páginas de 4 KiB y bitmap de dos bits por página: reservada, libre, asignada y pendiente de recuperación del loader. El bitmap pertenece al llamador durante toda la vida del asignador; en el kernel reside en `.bss`, dentro de la región Kernel. Cada instancia es no copiable. No hay heap ni instrucciones de hardware en el asignador físico.

`PhysicalAllocator::initialize` valida mapa ordenado, sin solapamientos ni desbordamientos, y capacidad del bitmap antes de modificarlo. Solo páginas completas de Usable entran inicialmente en el conjunto libre. Los bordes parciales, página cero y tipos desconocidos quedan reservados. BootloaderReclaimable queda pendiente; ACPI, Kernel, framebuffer y Reserved no se recuperan por esta operación.

`allocate` devuelve dirección física y `PageError`; agotamiento devuelve dirección cero con error y no altera contadores. `release` acepta exclusivamente páginas actualmente asignadas, alineadas y dentro del límite; doble liberación y páginas reservadas fallan sin modificar estado. La búsqueda continúa desde la última posición y evita entregar una página dos veces. No se requieren páginas contiguas.

`PhysicalMetrics.total_pages` cuenta páginas administrables, `free_pages` libres, `allocated_pages` asignadas y `reclaimable_pages` pendientes. Se conserva `total_pages = free_pages + allocated_pages`; la recuperación incorpora páginas al total administrable. `MemoryMetrics` usa esas cifras y registra fallos de página. Los contadores de fallos son acumulativos módulo 2^64.

## Concurrencia y propiedad

En esta etapa todas las operaciones de memoria se realizan en una CPU con IF=0, sin espera ni asignación recursiva. La clase pura no enmascara interrupciones: el llamador serializa acceso al bitmap, métricas y recuperación. El callback del timer todavía no asigna memoria. Antes de usar memoria desde tareas con IF=1 o SMP habrá que introducir secciones críticas explícitas; no asumir seguridad concurrente.

Arquitectura recibe `TableProvider` con callbacks de asignación, liberación y acceso físico; no incluye implementación privada de memoria ni conoce su bitmap. El proveedor devuelve páginas completas accesibles y conserva esa accesibilidad hasta liberarlas. Core conecta el asignador con HHDM. `PageTables` posee las páginas de las tablas, no las páginas hoja que mapea. `discard` libera un árbol sin activar; nunca se usa sobre CR3 activo. Un error de `map` puede dejar tablas intermedias vacías, recuperables con `discard`.

## Entorno propio de J1

El perfil implementado administra RAM bajo 4 GiB: bitmap de 256 KiB y hasta 512 regiones. El arranque rechaza RAM fuera de ese límite; el límite no cambia el layout BootInfo v1. El backend representa direcciones físicas de hasta 52 bits; ese formato no promete soporte hardware fuera del perfil QEMU actual.

Se construyen PML4/PDPT/PD/PT propias, exclusivamente con hojas de 4 KiB. Se mapean:

- RAM del mapa por HHDM, conservando su offset; huecos Reserved no se mapean indiscriminadamente.
- Imagen en su dirección virtual alta: texto RX, constantes R/NX y datos RW/NX.
- Alias HHDM de texto y constantes de solo lectura y NX; así no puede modificarse texto mediante otro alias.
- Cuatro páginas físicas para una pila de 16 KiB, con una página virtual de guarda inferior, desde `0xfffffe0000000000`. Una colisión de ese rango con otro mapeo produce fallo explícito.
- RSDP y framebuffer opcionales conservados; framebuffer con bits PCD/PWT, NX, sin incorporarlo al asignador. Se conserva el PAT heredado; no se afirma una configuración universal de tipos de memoria para otros equipos.

Los mapeos son de supervisor y el backend rechaza W+X, direcciones no canónicas, desalineación y remapeos incompatibles. No hay todavía espacios de usuario, demanda de páginas, reemplazo, unmap ni edición de tablas activas.

## Recuperación segura

Core copia mapa y cadenas a Kernel, conserva framebuffer/RSDP y publica `boot_snapshot` como vista inmutable de vida kernel. Su mapa es histórico; el estado libre/asignado pertenece al asignador. No se debe repetir la validación de entrada sobre esa vista ni usar el mapa histórico como lista de páginas libres.

GDT/IDT/TSS/IST ya son propias desde A2. La transición Assembly entra con IF=0, invalida traducciones heredadas (incluidas globales mediante CR4.PGE), instala CR3, abandona la pila antigua y llama a una continuación que no retorna. La instrucción y continuación permanecen en la imagen Kernel. No se lee ni se restaura la pila anterior.

Después se comprueban CR3, RSP, guarda y permisos; se eliminan los punteros a respuestas Limine mediante un callback conectado por el adaptador. El loader propio puede dejar ese callback ausente: la limpieza común no importa Limine. El código del adaptador está en la imagen Kernel y se conserva; no debe reentrarse después de recuperar las respuestas.

Solo entonces `reclaim_bootloader` vuelve libres las páginas completas marcadas como pendientes. La demo las sobrescribe con un patrón y continúa con asignación, IRQ/ticks y diagnósticos: demuestra que el recorrido probado no conserva referencias necesarias a datos, pila, tablas o código temporal del loader. No basta con cambiar CR3 ni con comprobar headers.

## Alternativas

Una lista libre dentro de las propias páginas simplifica metadatos, pero complica pruebas puras y distinguir doble liberación de reservas. El bitmap mantiene estado explícito y permite mapas sintéticos. Páginas grandes reducen tablas, pero se posponen para mostrar los cuatro niveles y permisos por página.

## Validación y referencias

Pruebas host de reservas, bordes, agotamiento, liberación inválida, métricas, traducción, permisos, conflicto y limpieza tras agotamiento de tablas; siete recorridos QEMU, incluidos fallo de página y NMI/protección general después de recuperar y sobrescribir memoria del loader.

Consultar [J1_RUNBOOK.md](../boot/J1_RUNBOOK.md) y el [Intel SDM, volumen 3](https://www.intel.com/content/www/us/en/developer/articles/technical/intel-sdm.html) para paginación y operaciones de invalidación de traducciones. PR #28 registra reproducción en Ubuntu/WSL2. La ruta UEFI propia y los datos opcionales reales siguen pendientes de reproducción.
