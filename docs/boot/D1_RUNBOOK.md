# D1: lectura y carga del ELF en el loader propio

Evidencia del paquete [D1](https://github.com/sandra-aliaga/so-minios/issues/42), la mitad de Boot-A del loader UEFI propio. La transferencia al kernel es [D2](https://github.com/sandra-aliaga/so-minios/issues/43) y sigue pendiente, así que esta ruta todavía no arranca el kernel: termina a propósito en el stub de la otra mitad.

## Reproducir

Con clang y lld instalados según [ADR-015](../decisions/ADR-015-custom-loader-toolchain.md):

```sh
sh boot/custom/build.sh
make kernel
```

Preparar una carpeta ESP con el loader propio y el ELF del kernel, y arrancarla con OVMF:

```sh
mkdir -p /tmp/esp/EFI/BOOT /tmp/esp/boot
cp build/custom/BOOTX64.EFI /tmp/esp/EFI/BOOT/BOOTX64.EFI
cp build/kernel-normal.elf /tmp/esp/boot/kernel.elf
cp /usr/share/OVMF/OVMF_VARS_4M.fd /tmp/OVMF_VARS.fd
qemu-system-x86_64 -machine q35 -accel tcg -cpu qemu64,+nx -smp 1 -m 256M \
  -display none -serial stdio -monitor none -no-reboot -no-shutdown \
  -drive if=pflash,format=raw,readonly=on,file=/usr/share/OVMF/OVMF_CODE_4M.fd \
  -drive if=pflash,format=raw,file=/tmp/OVMF_VARS.fd \
  -drive format=raw,file=fat:rw:/tmp/esp
```

La forma reproducible desde el flujo del repositorio se acuerda con OS-A en [D3](https://github.com/sandra-aliaga/so-minios/issues/44), porque toca el `Makefile` y `scripts/`.

## Salida real

En Ubuntu 26.04 bajo WSL2, con clang 21.1.8, lld 21.1.8, QEMU 10.2.1 y OVMF de la distribución:

```text
MINIOS_LOADER_START loader UEFI propio de MiniOS
MINIOS_LOADER_SEGMENT va=0xffffffff80000000 pa=0x000000000de1e000 bytes=16647 w=0 x=1
MINIOS_LOADER_SEGMENT va=0xffffffff80005000 pa=0x000000000de23000 bytes=3216 w=0 x=0
MINIOS_LOADER_SEGMENT va=0xffffffff80006000 pa=0x000000000de24000 bytes=329489 w=1 x=0
MINIOS_LOADER_ELF segmentos=3 base=0x000000000de1e000 bytes=356352 cero=328889
MINIOS_LOADER_FAIL paquete sin implementar
```

Qué demuestra cada línea:

- Los tres `PT_LOAD` del kernel quedan colocados con los permisos de su cabecera: `.text` ejecutable y no escribible, `.rodata` solo lectura, `.data` y `.bss` escribibles y no ejecutables. Ninguno es a la vez escribible y ejecutable.
- `bytes=356352` es `0x57000`, que coincide con `__kernel_image_end` menos `__kernel_image_start` del ELF enlazado.
- `cero=328889` son los bytes entre `p_filesz` y `p_memsz` comprobados uno a uno después de copiar. Es la evidencia de `.bss` limpio que pide el contrato de arranque.
- La base física la elige el firmware en cada arranque; no está fijada en el código y se publicará en `BootInfo`.
- El `MINIOS_LOADER_FAIL` final es el resultado esperado de D1: la transferencia es D2.

## Rechazos comprobados

Sobre copias de `build/kernel-normal.elf` manipuladas a propósito:

| Manipulación | Diagnóstico por COM1 |
|---|---|
| Clase a ELFCLASS32 | `la clase no es ELF64` |
| Orden de bytes a big endian | `el orden de bytes no es little endian` |
| Tipo a `ET_DYN` | `el tipo no es ET_EXEC` |
| Máquina a ARM | `la maquina no es x86-64` |
| `p_align` del primer `PT_LOAD` a 512 | `alineacion de segmento distinta de 4096` |

Un contrato inválido produce diagnóstico y detención, nunca un cuelgue ni una entrada al kernel con datos a medias.

El código rechaza además, sin un caso fabricado para cada uno: `PT_INTERP` y `PT_DYNAMIC`, `p_filesz` mayor que `p_memsz`, contenido de segmento fuera del archivo, segmentos con escritura y ejecución, segmentos por debajo de la base virtual fija, desbordamiento del espacio virtual, offset incongruente con la dirección virtual módulo 4096, tabla de program headers fuera del archivo, más segmentos de los admitidos y entrada fuera de la imagen.

## Recorrido del código

Todo en `boot/custom/src/elf_image.c`, con las estructuras del formato ELF privadas de esta mitad:

| Función | Responsabilidad |
|---|---|
| `load_kernel_image` | Protocolos del firmware, tamaño, lectura y liberación del búfer temporal |
| `check_header` | Firma, clase, orden de bytes, tipo, máquina y tabla de program headers |
| `measure_image` | Reglas por segmento y el intervalo virtual de la imagen |
| `place_segments` | Copia, comprobación del area sin archivo y relleno del `KernelImage` |
| `reject` | Diagnóstico del motivo por COM1 |

El búfer con el archivo se libera en cuanto termina la carga, antes de que D2 capture el mapa final: así no queda memoria viva marcada como reclamable sin motivo.

## Límites para quien continúe

No construye tablas de páginas, no publica `BootInfo` y no sale de los servicios de arranque: eso es D2. No publica framebuffer ni RSDP. El diagnóstico sale por COM1, que en QEMU es la consola serie; en hardware real sin puerto serie estas líneas no se verán hasta que el loader escriba también por la consola del firmware.
