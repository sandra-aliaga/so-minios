# A5: consola y shell real en CPL 3

## Estado y frontera

Sobre B6 integrada en PR #36 (`bd8a678`), A5 implementa la shell en user/shell. Parsing,
edición de línea y presentación corren en usuario. Core solo prepara la imagen/PCB,
conecta los servicios B6 y comprueba la terminación. No hay intérprete diagnóstico de
kernel que sustituya a la shell elegida. Start verifica CPL 3 antes de ejecutar shell_main.

Los únicos headers externos del ejecutable son los compartidos y los de user/include.
Read/Write, IDs, SystemInfo y Exit atraviesan int 0x80. No se accede a PCB, colas, puertos
ni registros de dispositivos desde el C++; la lectura CS de start solo verifica el nivel
de privilegio propio. SystemInfo conserva el layout y validación B6, sin punteros privados.

## Compilar y usar

Con las herramientas de SETUP y las versiones de formato de CI:

```sh
make shell
make run-shell
```

La VM q35/TCG utiliza una CPU, 256 MiB y OVMF. Esperar el saludo `MiniOS shell (CPL 3)` y
el prompt `minios> `. Escribir comandos en la terminal; QEMU conecta stdin a COM1. Ctrl+C
cierra QEMU en el host. El comando exit termina la shell, imprime el diagnóstico final
de la variante y deja la VM detenida; salir de la VM sigue siendo una acción del host.
No se ha probado aquí una sesión humana interactiva: la evidencia disponible es el runner
automático que utiliza la misma consola serie.

make run y make debug conservan su variante normal. `scripts/qemu.py --mode shell` permite
seleccionar explícitamente la imagen (requiere haberla construido). OVMF se autodetecta,
o se indican juntas MINIOS_OVMF_CODE y MINIOS_OVMF_VARS como en B6.

## Comandos y datos

| Sintaxis | Datos/efecto |
|---|---|
| help | Sintaxis de los siete comandos |
| echo [texto...] | Presentación local de hasta cuatro argumentos |
| id | IDs propios mediante ProcessId/ThreadId |
| info | ABI, PCB activos, threads vivos, llamadas y reintentos/errores de B6 |
| mem | Páginas físicas administradas: total, libres, asignadas |
| sched | Runnable/Running/Blocked de threads y ticks/frecuencia |
| exit [código] | Exit del thread; decimal 0..255, por defecto 0 |

Son comandos ASCII sensibles a mayúsculas. info/mem/sched consultan el estado disponible;
no fabrican tablas privadas ni implementan controles de políticas. total = libres +
asignadas en el asignador actual. Los conteos incluyen el PCB kernel del runtime donde
corresponda; no representan únicamente procesos de usuario. Los errores de B6 incluyen
Again por sondeo vacío, de ahí la etiqueta reintentos/errores. Los ticks no son tiempo
de CPU del comando ni una comparación de rendimiento.

Límite de línea: 63 caracteres y terminador; tokens: cinco incluido el comando. Espacios
y tabs separan argumentos; tabs se presentan como un espacio. CR, LF y CRLF producen
una sola aceptación de línea. Backspace/DEL borran un carácter; una línea vacía conserva
el prompt. Otros controles/bytes fuera de ASCII imprimible se ignoran. Al superar 63
caracteres se descarta toda la línea hasta el siguiente terminador, incluso si se intenta
borrar después; nunca se ejecuta el prefijo. No hay comillas, escapes, historial, flechas,
pipes ni variables. Un comando desconocido o argumentos inválidos reciben mensajes útiles
y permiten continuar. No hay comandos de archivos antes de A6.

La shell divide escritura en fragmentos de hasta 256 bytes y completa los prefijos parciales.
Again se reintenta en CPL 3 con IF=1; el timer puede preemptar. Un error de lectura/escritura
distinto de Again termina el thread con código 1. No se añade espera bloqueante, teclado
PS/2/USB ni framebuffer; la consola del perfil es COM1.

## Compilación de usuario y memoria

Se usa el mismo GCC/Clang nativo x86-64 y C++17 freestanding, con modelo small para usuario,
ISA base x86-64, sin PIE, libc, excepciones, RTTI, red zone, stack protector ni SIMD.
El target kernel conserva sus flags/modelo anteriores. Binutils objcopy extrae la imagen;
no se necesita un SDK adicional ni un compilador cruzado para esta variante.

user/shell/linker.ld produce un ELF estático de usuario con entrada 0x400000. Código/rodata
se limitan a una página RX. Datos inicializados, GOT y constructores globales se rechazan;
BSS se limita a la página RW/NX en 0x600000 que prepara B5. Los arrays/estado de la shell
se encuentran en sus pilas/datos; el runtime de usuario aporta memcpy/memset propios.

El binario text/rodata se incorpora con incbin en rodata del kernel, se copia por la API
UserImage existente y se ejecuta en un PCB propio con pila de usuario de cuatro páginas.
No se interpretan headers ELF en tiempo de ejecución ni se cargan programas arbitrarios.
Las dependencias CMake obligan a construir ELF/bin antes del objeto que lo incorpora;
`make check` también verifica la construcción de la imagen desde cero.

Artefactos generados: build/user-shell.elf, build/user-shell.bin, build/kernel-shell.elf y
build/esp-shell. No versionarlos. Los límites de B5 (una CPU, recursos acotados, canarios
sin guarda en las pilas kernel/privilegio) siguen vigentes. Al terminar, core vuelve al
supervisor, exige una salida sin fallo y libera el PCB; las páginas vuelven al baseline.

## Regresión y evidencia

```sh
make format-check
make test
make lint
prek run --all-files
```

make test construye doce suites host, la imagen de usuario y quince variantes QEMU. La
suite shell_input comprueba tokenización, límites, códigos exit, edición, tabs, CRLF y
recuperación después de overflow. Son pruebas de lógica; no prueban CPL 3 por sí solas.

El recorrido shell espera el prompt, escribe bytes reales al UART y valida cada respuesta
antes de continuar. scripts/shell_session.py prueba help, echo, id, info, mem, sched,
comando desconocido, argumentos inválidos, exceso de tokens/línea, borrado con DEL, tab,
línea vacía y exit 7. La entrada se dosifica para no saturar la FIFO. Los números de IDs
son positivos; páginas cumplen total=libres+asignadas; Running=1 y frecuencia=100 en esta
carga. No se compara el texto con métricas hardcodeadas de otra ejecución.

La salida de echo se exige en una línea propia, para no confundir el eco de entrada con
la ejecución del comando. El runner rechaza que aparezca el éxito del kernel antes de
completar la conversación o que reaparezca un prompt después de exit. Core comprueba
Exit y ausencia de user_faults, además del baseline de páginas. Marcador final:

```text
MINIOS_SHELL_OK cpl=3 exited=1 faults=0 reclaimed=ok
```

El log original queda en build/smoke/shell/serial.log y CTest en build/Testing/Temporary.
El ELF inspeccionado tiene entrada 0x400000 y código/rodata RX; la imagen inicial cupo en
una página con el compilador local. El tamaño puede variar con GCC 13/14 y lo limita el
linker en cada build. Los checks remotos deben consultarse en la PR correspondiente.
Conservar logs/ELF/imágenes fuera de Git. La prueba automatizada no acredita reproducción
por otra integrante: J3 continúa aplazada en Backlog y PR #34 en borrador.
