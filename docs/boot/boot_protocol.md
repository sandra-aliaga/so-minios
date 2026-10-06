# Protocolo de arranque de MiniOS, versión 1

Estado: contrato versión 1 aceptado para la implementación académica inicial; ver ADR-002 y ADR-004. El usuario aprobó las decisiones de arranque. Todavía no existen loader ni entrada ejecutable. La propuesta anterior de 104 bytes se reemplaza por este layout de 128 bytes antes de la primera implementación; ningún consumidor ejecutable depende de aquella propuesta. Los cambios incompatibles posteriores requieren una nueva versión y coordinación entre equipos.

Las declaraciones de referencia están en `shared/include/minios/boot/boot_info.hpp`. Usan layout natural de C++ en x86-64, enteros little-endian y ninguna estructura empaquetada, puntero, contenedor STL ni campo de bits específico del compilador. Las implementaciones Assembly y UEFI usan los mismos offsets. Las comprobaciones de ABI están en `tests/contracts/boot_contract.cpp`. No añadir campos ni reinterpretarlos sin revisión coordinada.

## Distribución de campos de BootInfo

`BootInfo` ocupa 128 bytes y tiene alineación de 8 bytes.

| Campo | Offset | Significado |
|---|---:|---|
| magic | 0 | `0x4d494e494f534249` |
| version | 8 | uint32, actualmente 1 |
| byte_size | 12 | uint32, debe ser 128 en la versión 1 |
| memory_map_address | 16 | Dirección física del arreglo obligatorio MemoryRegion |
| memory_map_count | 24 | uint64, cantidad de entradas, debe ser mayor que cero |
| framebuffer | 32 | Estructura Framebuffer opcional de 40 bytes |
| rsdp_address | 72 | Dirección física opcional del RSDP de ACPI |
| bootloader_name_address | 80 | Dirección física opcional de una cadena terminada en NUL |
| command_line_address | 88 | Dirección física opcional de una cadena terminada en NUL |
| flags | 96 | Reservado; debe valer cero |
| direct_map_offset | 104 | uint64, offset obligatorio del HHDM |
| kernel_physical_base | 112 | uint64, base física del bloque contiguo de la imagen |
| kernel_byte_size | 120 | uint64, tamaño reservado del bloque de la imagen, en bytes |

Cero indica ausencia en direcciones opcionales. El loader pone a cero los campos reservados y toda la estructura framebuffer si no dispone de uno soportado. Las cadenas terminan dentro de 256 bytes, incluido el NUL. Una línea de comandos vacía puede estar ausente o apuntar a una cadena vacía. El nombre identifica el loader solo para observación; el kernel no puede depender de un nombre concreto.

## Regiones de memoria

`MemoryRegion` ocupa 24 bytes y tiene alineación de 8. `physical_start` y `length` son uint64 en offsets 0 y 8; `kind` es uint32 en 16; `reserved` es uint32 en 20. Cada región describe `[physical_start, physical_start + length)` en bytes. Las regiones están ordenadas, no vacías, sin solapamientos ni desbordamiento de uint64. Los huecos están reservados; nunca son utilizables implícitamente. Dividir rangos del firmware alrededor de asignaciones.

El kernel solo asigna páginas físicas completas contenidas íntegramente en rangos Usable. La unidad de asignación es de 4 KiB (`kPageBytes`). La política del asignador corresponde al módulo de memoria.

| Tipo | Valor | Regla de asignación |
|---|---:|---|
| Reserved | 0 | Nunca asignar; incluye tipos de firmware desconocidos y MMIO |
| Usable | 1 | Utilizable tras validar el mapa |
| AcpiReclaimable | 2 | Conservar hasta copiar las tablas ACPI necesarias |
| AcpiNvs | 3 | No recuperar en operación normal |
| BootloaderReclaimable | 4 | Recuperar solo tras copiar los datos y reemplazar los mapeos del loader |
| Kernel | 5 | Imagen y asignaciones permanentes del kernel; no liberar como páginas ordinarias |
| Framebuffer | 6 | Memoria de dispositivo; no asignar como RAM |

El loader registra pila, BootInfo, cadenas, arreglo del mapa, tablas de páginas, código y datos propios, segmentos del kernel, reservas del firmware, ACPI y framebuffer. Nada de ello puede solaparse con Usable. La RAM del loader usada solo para transferencia puede marcarse BootloaderReclaimable. La memoria persistente de servicios de ejecución del firmware es Reserved. El futuro kernel trata los tipos desconocidos como Reserved.

## Framebuffer

La versión 1 solo representa RGB empaquetado. Los formatos indexados o no soportados se indican como ausentes. Tamaño: 40 bytes; alineación: 8.

| Campo | Offset | Tipo |
|---|---:|---|
| physical_address | 0 | uint64 |
| byte_size | 8 | uint64 |
| width / height / pitch_bytes | 16 / 20 / 24 | uint32 cada uno |
| bits_per_pixel | 28 | uint16 |
| red_shift / red_bits | 30 / 31 | uint8 cada uno |
| green_shift / green_bits | 32 / 33 | uint8 cada uno |
| blue_shift / blue_bits | 34 / 35 | uint8 cada uno |
| reserved | 36 | uint32 |

Si existe framebuffer, dimensiones y pitch son positivos, bits_per_pixel vale 24 o 32 y `pitch_bytes >= width * (bits_per_pixel / 8)`. Además, `byte_size >= pitch_bytes * height`. Comprobar desbordamientos de todas las operaciones y de la dirección final. Los canales son no vacíos, no se solapan y caben en bits_per_pixel. Los desplazamientos se cuentan desde el bit menos significativo del píxel little-endian; ignorar bits sin uso. Reservar todo byte_size y reconciliar sus límites redondeados a 4 KiB: los bytes vecinos de esas páginas no pueden permanecer Usable ni alojar datos vivos con requisitos de caché incompatibles. No mapear la misma página física como RAM write-back y framebuffer con otro tipo de caché; reservar los bordes o rechazar el solapamiento. Mapearlo mediante HHDM con escritura y tipo de memoria apropiado para dispositivos; sin caché es un punto de partida conservador. No tratarlo ciegamente como RAM con caché write-back.

## Direcciones y HHDM

Los campos de dirección de BootInfo, MemoryRegion y Framebuffer son **físicos**. La única excepción conceptual es `direct_map_offset`, un desplazamiento, no una dirección física. El argumento de entrada al kernel es un **puntero virtual HHDM** a BootInfo. Para un rango garantizado como mapeado:

```text
dirección virtual = direct_map_offset + dirección física
```

Comprobar desbordamiento y que todo el rango resultante esté en la mitad superior canónica de cuatro niveles, entre `0xffff800000000000` y `0xffffffffffffffff`. El offset es no nulo y múltiplo de 4096; se entrega en cada arranque y no se fija en el código del kernel. Los rangos HHDM no se solapan con la imagen virtual del kernel. No hay garantía de mapeo de identidad.

HHDM cubre la RAM Usable, BootloaderReclaimable y Kernel, además de AcpiReclaimable y AcpiNvs cuando existan, el framebuffer declarado y los rangos que contengan las tablas ACPI publicadas. Los huecos, MMIO arbitraria y el resto de Reserved no se presuponen mapeados. Para cubrir datos parciales se redondean mapeos a límites de página; eso no convierte los bytes vecinos en memoria utilizable. No dereferenciar una dirección solo por figurar en el mapa.

BootInfo, su arreglo de memoria y cadenas son búferes contiguos, alineados según sus tipos y contenidos en BootloaderReclaimable. Las direcciones obligatorias son no nulas. Si `rsdp_address` está presente, el loader/adaptador garantiza también el acceso HHDM a las tablas ACPI referenciadas y necesarias; no basta con mapear solo el RSDP. Los permisos de los alias HHDM heredados no se consideran aislamiento definitivo: el kernel configura sus propios permisos al reemplazar tablas.

## Ubicación de la imagen

`kKernelVirtualBase` fija `0xffffffff80000000`. `kernel_physical_base` es no nulo y está alineado a 4 KiB; el loader elige dónde reservar el bloque, sin una dirección física fija. `kernel_byte_size` es positivo, múltiplo de 4 KiB y abarca desde la base hasta el final redondeado del último segmento PT_LOAD, incluidos huecos reservados. Todos esos bytes se clasifican Kernel. Rechazar desbordamientos físicos y virtuales y solapamientos con otros datos vivos.

Para una dirección dentro de un segmento cargado:

```text
física = kernel_physical_base + (virtual - kKernelVirtualBase)
```

La primera dirección PT_LOAD es la base virtual fija. La entrada y todos los segmentos caben en la ventana superior de 2 GiB sin desbordamiento. El acceso a la imagen por sus direcciones de enlace y el acceso HHDM son mapeos distintos. El contrato de carga detallado está en `bootloader_kernel_contract.md`.

## Vida útil y validación

Los datos siguen válidos hasta que el kernel los copie y deje de usar pila, descriptores y tablas del loader. No modificarlos después de la transferencia. El mapa final incluye todas las reservas de la transferencia y no cambia tras su captura, salvo el reintento UEFI documentado en el contrato.

Antes de consumir referencias, comprobar magic, versión exacta, byte_size exacto, flags reservados, alineaciones, cantidad de regiones y multiplicaciones, rangos sin desbordamiento, offset HHDM, bases de imagen y reservas. Validar primero los escalares de BootInfo; el loader garantiza que el puntero inicial sea legible. Acotar cadenas a 256 bytes. La cantidad de regiones es un dato no confiable, no una solicitud de asignación. Rechazar campos obligatorios inválidos con diagnóstico; desactivar opcionales no soportados. Validar checksums y límites ACPI antes de usar sus datos.

Las aserciones de ABI comprueban formato, no mapeos reales ni comportamiento del loader. El siguiente paso es implementar y probar en QEMU el contrato ya acordado. Faltan elegir y fijar versiones de dependencias y crear los artefactos de compilación; no faltan decisiones de formato ELF, base virtual, HHDM ni punto de entrada.

## Implementación inicial A1

El consumidor y el adaptador Limine ya se probaron en QEMU; ver A1_RUNBOOK.md. Límite actual: 512 regiones normalizadas. Los campos opcionales se entregan a cero y los datos/pila se reservan BootloaderReclaimable. No se recupera todavía memoria del loader. El contrato y offsets siguen siendo v1/128 bytes.
