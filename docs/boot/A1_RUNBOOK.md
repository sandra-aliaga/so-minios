# A1: primer arranque verificable

A1 produce un kernel ELF original que arranca con Limine en UEFI, valida BootInfo y escribe por COM1. Al terminar muestra `MINIOS_BOOT_OK` y detiene la CPU con interrupciones deshabilitadas. Todavía no crea procesos, no planifica y no ofrece shell.

## Reproducir

Desde un clon en x86-64, instalar las herramientas de SETUP.md, QEMU y OVMF. La primera preparación descarga el binario Limine fijado por artifacts.json; las siguientes usan la caché verificada.

```sh
make check
make kernel
make image
make run
```

`make image` prepara `build/esp/` con `EFI/BOOT/BOOTX64.EFI`, configuración y kernel. No genera todavía una ISO ni una imagen de disco portable. QEMU presenta esa carpeta como disco FAT virtual; no necesita xorriso ni mtools para esta ruta de desarrollo. Salir de `make run` con Ctrl+C.

El comando real usa QEMU q35, TCG, una CPU, 256 MiB y OVMF sin Secure Boot, con consola serie y sin ventana gráfica. Copia un template VARS por ejecución; los temporales FAT permanecen en `build/qemu-tmp/`.

## Pruebas

```sh
make format-check
make lint
make test
```

`make check` compila headers independientes y ejecuta pruebas host de validación. `make kernel` comprueba ELF64 ET_EXEC, entrada ejecutable, páginas de 4 KiB, segmentos sin W+X y datos de `.bss` no contenidos en el archivo. `make smoke` construye y ejecuta cuatro variantes separadas:

| Variante | Resultado requerido |
|---|---|
| normal | `.bss` en cero, BootInfo v1/128 bytes y MINIOS_BOOT_OK |
| bad_magic | MINIOS_BOOT_REJECTED por identificación inválida |
| bad_map | MINIOS_BOOT_REJECTED por mapa sin reserva BootloaderReclaimable |
| exception | Excepción real UD2, vector 6, diagnosticada por la IDT temprana |

Los casos negativos modifican datos de prueba en el adaptador antes de transferirlos; no simulan éxito desde el host. La variante normal no contiene esa inyección. Los logs reales quedan en `build/smoke/<variante>/serial.log`. El harness espera mensajes concretos, falla si no llegan y termina su proceso QEMU; un timeout aislado no cuenta como éxito.

Se verificó este recorrido con GCC 16.2.1, QEMU 11.1.1, OVMF 202608 y Limine 12.9.3. No se ha ejecutado todavía la reproducción en Windows/WSL ni el loader UEFI propio.

## Recorrido del código para la defensa

1. `linker.ld` establece dirección virtual fija, tres PT_LOAD y `_start` como entrada ELF.
2. Limine usa Entry Point para entrar a `limine_entry` en Assembly, que alinea la pila y llama al adaptador C++.
3. `limine_adapter.cpp` comprueba respuestas nativas, modo de CPU/firmware y `.bss`. Reserva 32 KiB de Usable para BootInfo, hasta 512 regiones y pila de 16 KiB; marca ese bloque temporal como BootloaderReclaimable. Esta reserva de transferencia no es el asignador físico de B.
4. Normaliza el mapa y clasifica la imagen contigua como Kernel. Los campos de dirección son físicos; el puntero de entrada y la pila son virtuales HHDM.
5. `enter_kernel` cambia RSP y salta a `_start`; este llama a `kernel_entry` con la alineación System V acordada.
6. `kernel_entry` configura salida/diagnóstico mínimo, valida cabecera, mapa y reserva del propio BootInfo y registra el resultado.
7. La parada final es centralizada. Panic registra un error fatal; no devuelve control al loader.

El logger recibe un destino mediante función, en vez de estar ligado a COM1. El driver serie usa las operaciones de puertos de arquitectura. La IDT mínima tiene 32 entradas fatales y un callback; no constituye la implementación completa de IRQ/timer de A2.

## Qué debe conservar B

BootInfo v1 y sus offsets no cambiaron. El mapa normalizado identifica imagen, tabla/datos del loader y pila de transferencia; no asignar ninguna página BootloaderReclaimable hasta reemplazar **todas** las referencias vivas. A1 mantiene las tablas/GDT del loader y una pila temporal: todavía no se recupera esa memoria ni se implementa el asignador del OS.

El consumidor actual acepta como máximo 512 regiones, definido en core/boot_validation.hpp; el adaptador limita el mapa nativo a 508 para disponer de espacio de partición. No se trunca el mapa silenciosamente. El loader propio debe respetar este límite de implementación o coordinar su ampliación.

## Límites deliberados

- No publica framebuffer, RSDP, nombre ni línea de comandos: campos opcionales a cero. ACPI se consume más adelante.
- Conserva GDT/tablas de páginas del loader; IRQ, timer, TSS/IST y memoria propia corresponden a etapas siguientes.
- Diagnóstico temprano de excepciones fatal, una CPU, stack válido e IF=0. No se afirma seguridad SMP ni recuperación ante una pila corrupta.
- C++ freestanding con compilador nativo x86-64, sin libc/libstdc++ enlazadas, excepciones, RTTI, red zone, PIE ni SIMD. runtime.cpp aporta solo memset/memcpy que puede emitir el compilador.
- La carpeta EFI/QEMU es un artefacto de desarrollo; el empaquetado final del equipo se define después.

## Depuración

```sh
make debug
```

QEMU queda pausado y ofrece GDB en `127.0.0.1:1234`. Cargar símbolos desde `build/kernel-normal.elf`; un breakpoint de hardware evita exigir memoria virtual del kernel antes de que el loader la mapee. El cliente GDB es opcional y debe instalarse aparte. El smoke test verifica ejecución; no acredita una sesión interactiva GDB ya realizada.
