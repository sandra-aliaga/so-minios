# ADR-014: shell C++ embebida sobre el perfil B5/B6

## Estado

Implementación validada en PR #37 (A5, #15), sobre B6 integrada en `bd8a678`.
La revisión de noviembre incorpora main `e98153f`, con D0/D1 conservadas.

## Decisión

Ejecutar parsing, edición y presentación en CPL 3 con los servicios B6 existentes. La
consola es COM1 no bloqueante; el usuario maneja Again y escrituras parciales. No hay
cambio de ABI, control de políticas sin servicio ni intérprete de comandos de kernel.

Compilar un ejecutable C++17 freestanding separado con el compilador nativo y modelo small,
linkeado en las direcciones fijas de B5. Objcopy extrae text/rodata y el kernel incorpora
los bytes como imagen UserImage. El linker comprueba entrada/layout, máximo de una página
RX, ausencia de datos inicializados/GOT/constructores y BSS de una página. El build hace
explícitas las dependencias y no cambia flags del kernel ni añade toolchain externo.

Esto permite ejecutar código C++ real y probar los wrappers de B6 sin implementar un
loader ELF general ni ampliar los contratos de memoria. Un cambio de layout o capacidad
requiere revisar este perfil y sus consumidores juntos. El runtime de usuario es propio
para memcpy/memset; nunca enlaza libc del host ni llama al runtime C++ privado del kernel.

## Consecuencias y evidencia

Siete comandos acotados, líneas de 63 caracteres y cinco tokens, edición simple de ASCII.
Estado y métricas se consultan por la ABI y Exit termina el thread. Sin archivos, historial,
flechas, comillas ni espera bloqueante. El sondeo activo puede producir muchos Again;
no es una medición de rendimiento. La variante normal conserva la demo PIT.

Host comprueba la lógica y construye la imagen; QEMU escribe comandos reales por UART y
verifica respuestas, métricas, errores, edición y terminación con páginas recuperadas.
Start exige CPL 3. Consultar [A5_RUNBOOK.md](../kernel/A5_RUNBOOK.md). La reproducción
humana J3 y el loader propio siguen pendientes.
