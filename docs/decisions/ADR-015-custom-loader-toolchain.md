# ADR-015: Toolchain del loader UEFI propio

## Estado

Propuesto por Boot-A y Boot-B el 2026-11-15; a confirmar con OS-A en la revisión del PR, porque toca `docs/SETUP.md`. Fija el método de compilación que `docs/SETUP.md` §7 dejaba pendiente. No implementa carga de ELF ni transferencia: esos son D1 (#42) y D2 (#43).

## Contexto

El firmware UEFI ejecuta aplicaciones **PE/COFF**, el formato de Windows, no el ELF que produce el kernel. Hacía falta elegir un compilador que emita PE/COFF y registrarlo, como pide `docs/SETUP.md` §7: «Registrar el toolchain elegido; no adivinar que un ELF del kernel sea una aplicación UEFI».

La receta más difundida, gnu-efi con `objcopy --target=efi-app-x86_64`, no funciona con el binutils de Ubuntu 26.04 del equipo: `objdump --info` no declara ningún objetivo EFI, así que ese paso falla sin parchear la herramienta.

## Decisión

Compilar el loader con **clang y lld**, que emiten PE/COFF directamente:

- Objetivo `x86_64-unknown-windows`, que además aplica la convención de llamada x64 de Microsoft que exige el firmware.
- Enlazado con `ld.lld -flavor link /subsystem:efi_application /entry:efi_main /nodefaultlib`.
- Compilación `freestanding`, C17, sin librería estándar, con `-fshort-wchar` para las cadenas `CHAR16` del firmware, `-mno-red-zone` y `-mno-stack-arg-probe`.
- `boot/custom/build.sh` produce `build/custom/BOOTX64.EFI`; acepta `CC` y `LLD` para entornos con nombres versionados.
- Instalación en las máquinas del equipo: `sudo apt install clang lld`.

El kernel **sigue compilándose con GCC**: esta decisión no cambia su toolchain ni sus scripts. El empaquetado reutiliza la carpeta ESP que ya usa la ruta Limine, sustituyendo `EFI/BOOT/BOOTX64.EFI`; no se añaden herramientas de ISO ni de FAT.

## Alternativas consideradas

- **gnu-efi con GCC**: descartada por el objetivo `efi-app-x86_64` ausente en el binutils del equipo. Habría que compilar binutils o recurrir a conversiones manuales del PE.
- **mingw-w64**: funciona y se mantiene en la familia GCC, pero añade un compilador cruzado completo para producir un binario de unos diez kilobytes, con flags de enlazado menos directos.
- **EDK2**: el SDK oficial resuelve mucho más de lo que pide el alcance académico y oculta justo lo que se quiere poder explicar en la defensa.
- **Reutilizar el GCC del kernel**: imposible sin un paso de conversión, porque produce ELF.

## Consecuencias

El repositorio queda con dos toolchains de destino, documentados: GCC para el kernel y clang para el loader. Quien solo trabaje en el kernel no necesita instalar clang ni lld.

Evidencia de que el método funciona, obtenida con el esqueleto de D0 en Ubuntu 26.04 bajo WSL2: `build.sh` genera un `PE32+ executable for EFI (application), x86-64`, el firmware OVMF lo ejecuta en QEMU q35 y el loader imprime su marcador por COM1 antes de detenerse con el diagnóstico de los paquetes pendientes. Un marcador por serie no acredita carga del kernel; eso corresponde a D1 y D2.

El diagnóstico del loader usa COM1 directamente y no `ConOut`, porque la consola del firmware deja de existir tras `ExitBootServices`, que es el tramo donde más importa poder explicar un fallo.
