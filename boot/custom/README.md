# Bootloader UEFI propio

El loader arranca MiniOS sin Limine: carga el ELF del kernel, construye sus tablas de páginas y el HHDM, entrega `BootInfo` v1 y salta a `_start`. Está probado en QEMU con OVMF. Paquetes: [D0](https://github.com/sandra-aliaga/so-minios/issues/41), [D1](https://github.com/sandra-aliaga/so-minios/issues/42), [D2](https://github.com/sandra-aliaga/so-minios/issues/43) y [D3](https://github.com/sandra-aliaga/so-minios/issues/44).

Evidencia: [D1_RUNBOOK.md](../../docs/boot/D1_RUNBOOK.md) para la carga del ELF y [D3_RUNBOOK.md](../../docs/boot/D3_RUNBOOK.md) para la integración y la comparación con Limine.

## Propósito

Desarrollar una ruta de arranque propia, independiente del kernel.

## Responsabilidades

Cargar el kernel, recopilar datos de plataforma, preparar el estado de entrada documentado y producir `BootInfo`.

## Fuera de su alcance

Inicialización del kernel, gestión de procesos, planificación y estructuras privadas del kernel.

## API pública

Usar `shared/include/minios/boot/boot_info.hpp`. Leer [boot_protocol.md](../../docs/boot/boot_protocol.md) y [bootloader_kernel_contract.md](../../docs/boot/bootloader_kernel_contract.md) antes de implementar. El contrato establece ELF64 estático, HHDM, BootInfo v1 y salto a `_start`.

El loader es C y no puede incluir el header C++ del kernel, así que `include/minios/boot_custom/boot_info.h` repite el layout y lo afirma con `_Static_assert`, offset por offset. Si el contrato cambia, ambos archivos cambian juntos y se avisa a OS-A, que mantiene los consumidores.

## Frontera entre las dos mitades

Acordada en D0 y congelada: cambiarla exige coordinar entre Boot-A y Boot-B.

| Archivo | Responsable | Contenido |
|---|---|---|
| `include/minios/boot_custom/uefi.h` | ambos | Tipos y tablas del firmware |
| `include/minios/boot_custom/boot_info.h` | ambos | Espejo del contrato compartido |
| `include/minios/boot_custom/loader.h` | ambos | `LoaderStatus` y `KernelImage` |
| `src/main.c`, `src/console.c`, `src/uefi.c`, `src/runtime.c` | ambos | Entrada, diagnóstico por COM1 e infraestructura |
| `src/elf_image.c` | Boot-A | `load_kernel_image`: abrir, validar y cargar el ELF |
| `src/transfer.c` | Boot-B | `transfer_to_kernel`: tablas, HHDM, mapa, salida de boot services y salto |

`load_kernel_image` devuelve un `KernelImage` con la base física, el tamaño reservado, la entrada, los segmentos con sus permisos y los bytes verificados en cero. `transfer_to_kernel` lo consume y no retorna cuando tiene éxito.

## Dependencias

Contrato compartido y el toolchain de [ADR-015](../../docs/decisions/ADR-015-custom-loader-toolchain.md): clang y lld. Nunca headers privados del kernel.

## Estado bajo su responsabilidad

Interacciones con firmware, asignaciones de carga y almacenamiento de datos antes de transferir el control. La vida útil sigue el contrato de arranque.

## Invariantes

El kernel recibe `BootInfo`, no objetos de protocolos UEFI. Mantener compatibles las rutas propia y Limine. Las tablas del firmware declaran todas sus ranuras en orden: omitir una desplaza los punteros siguientes y las llamadas fallan en silencio.

## Modelo de concurrencia

La transferencia es una entrada de una sola dirección. La concurrencia del firmware y el inicio de procesadores siguen el contrato de estado de máquina. No se mantienen bloqueos del kernel al entrar.

## Métricas expuestas

Ninguna. Identificación y datos de plataforma describen el arranque, no medidas de ejecución del kernel.

## Comportamiento ante errores

Informar fallos de carga o preparación antes de entrar al kernel. No entregar datos obligatorios parcialmente válidos. El diagnóstico va por COM1 y no por `ConOut`, porque la consola del firmware desaparece tras `ExitBootServices`.

## Compilar y ejecutar

```sh
sudo apt install clang lld
make run-custom
```

`make run-custom` compila el kernel y el loader, prepara `build/esp-custom` y arranca QEMU. Para llegar a la shell por esta ruta:

```sh
make shell bootloader-custom
python3 boot/custom/run.py --mode shell
```

Se sale con `Ctrl+C`. `sh boot/custom/build.sh` compila solo el loader en `build/custom/BOOTX64.EFI`, que no se versiona; con nombres versionados: `CC=clang-21 LLD=ld.lld-21 sh boot/custom/build.sh`.

## Cómo ampliar el módulo

Headers locales en `include` e implementación en `src`. Coordinar cambios del contrato con ambas rutas y `core`.

## Trabajo futuro

Publicar el framebuffer del firmware para habilitar una consola de pantalla y el RSDP de ACPI. Probar en hardware real. Incorporar al CI la compilación y el arranque de esta ruta. Decidir si el contrato de arranque exige la LDT nula, según los límites de [D3_RUNBOOK.md](../../docs/boot/D3_RUNBOOK.md).
