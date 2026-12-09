# Integración continua

El workflow `.github/workflows/ci.yml` ejecuta los mismos comandos que se usan localmente
en cada PR, cada push a `main` y mediante ejecución manual. Cada job empieza con un clon
limpio y sin caché de compilación: una prueba cuyo ejecutable no se construye debe fallar.

## Comprobaciones

| Check | Entorno | Validación |
|---|---|---|
| Formato, contratos y análisis | Ubuntu 24.04, GCC 13, Python 3.12 | Formato, headers, suites host, ELF y clang-tidy 18 |
| Arranque QEMU con GCC 14 | Ubuntu 26.04, GCC 14, QEMU y OVMF | Suites host, ELF y quince recorridos UEFI con una CPU |

clang-format 22.1.8 y Ruff 0.16.4 están fijados para evitar diferencias de formato entre
máquinas. Las acciones oficiales están fijadas a commits; sus versiones figuran en
comentarios. Actualizar versiones exige revisar el diff y volver a ejecutar las comprobaciones.

`make check` construye `host_checks` antes de ejecutar CTest. Al registrar una suite nueva
en CMake, añadir su ejecutable a las dependencias de `host_checks` con `add_dependencies`.
Esto evita depender de un ejecutable sobrante de una compilación anterior.

## Compatibilidad de QEMU

El perfil PIC/PIT con APIC globalmente desactivado requiere QEMU 9.0 o posterior.
QEMU 8.2 de Ubuntu 24.04 bloquea la prueba normal al esperar la primera IRQ, incluso
después de compilar y enlazar correctamente. La corrección oficial
[c2e6d7d](https://github.com/qemu/qemu/commit/c2e6d7d8e7fc270a90c61944ef36574b1549ddcf),
incluida en QEMU 9.0, respeta el estado del APIC antes de encaminar las IRQ del PIC.

Se reprodujo el bloqueo con QEMU 8.2.2 y el ELF de GCC 14 del runner. El mismo ELF y
firmware OVMF de Ubuntu 24.04 completan la prueba normal con QEMU 11.1.2. Por ello,
solo el job de arranque usa Ubuntu 26.04 con QEMU reciente; conserva GCC 14 y los recorridos,
sin cambiar el kernel ni relajar las condiciones del test. El job de análisis
permanece en Ubuntu 24.04 con GCC 13. El job de arranque registra compilador, QEMU y OVMF.

## ISA del kernel y compilación host

Los targets del kernel fijan `-march=x86-64 -mtune=generic`, además de excluir SIMD y
red zone. Así el compilador del runner no incorpora instrucciones ajenas a `qemu64`.
El primer job Ubuntu 26.04 reveló `shrx` (BMI2) dentro de `serial::write_hex`: el ELF
enlazaba, pero la CPU emulada generaba una excepción de instrucción inválida al ejecutarlo.
Las suites host no reciben esta restricción. El test QEMU sigue comprobando la CPU base;
no se amplían sus extensiones para aceptar el código emitido por defecto en el runner.

## Resultados y límites

Los jobs conservan durante siete días los resultados host y, en el job QEMU, el ELF normal
y los logs serie disponibles, incluso si falla un paso. Un artefacto parcial no demuestra
éxito; comprobar la conclusión del job y los mensajes de cada recorrido.

Los permisos del workflow son de lectura del repositorio. Las PRs usan `pull_request`;
no necesitan secretos ni permisos de escritura. No se publican releases ni se despliega
un sistema: los artefactos facilitan la revisión y reproducción del kernel actual.

La ejecución en GitHub solo queda verificada cuando se publica el workflow y termina
su primer run. Ejecutar los comandos localmente no acredita los runners de Ubuntu.

## Protección de main

Después del primer run, configurar una regla de protección o ruleset para `main` que
requiera PR y los dos checks de la tabla antes de integrar. El YAML por sí solo no impide
un merge con comprobaciones fallidas. Esta configuración se realiza en GitHub y no forma
parte de los archivos del repositorio.

## Referencias

- [Sintaxis y permisos de GitHub Actions](https://docs.github.com/en/actions/reference/workflows-and-actions/workflow-syntax).
- [Entorno Ubuntu 24.04 de los runners](https://github.com/actions/runner-images/blob/main/images/ubuntu/Ubuntu2404-Readme.md).
- [Entorno Ubuntu 26.04 de los runners](https://github.com/actions/runner-images/blob/main/images/ubuntu/Ubuntu2604-Readme.md).
- [Acción oficial de artefactos](https://github.com/actions/upload-artifact).

La comprobación host construye además el ELF/imagen embebida de la shell A5. El linker
aplica los límites del perfil B5 con cada compilador. El recorrido shell escribe comandos
por UART y valida respuestas reales; no sustituye su ejecución por el parser host.

A6 añade la suite `ramfs` y amplía el recorrido `shell` con el mutex público de B7.
B9 añade la suite `fcfs_policy` (dieciséis suites host en total) y la variante QEMU `compare`
(dieciocho recorridos QEMU en total) para FCFS, Round Robin y Lottery.
