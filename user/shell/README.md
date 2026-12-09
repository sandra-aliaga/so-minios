# Shell de usuario

A5 implementa una shell C++17 en CPL 3 usando exclusivamente los servicios B6. El kernel
crea el proceso y conecta consola/dispatcher; no analiza comandos ni imprime sus resultados.

## Comandos

| Comando | Resultado |
|---|---|
| help | Lista de comandos y sintaxis |
| echo [texto...] | Muestra hasta cuatro argumentos, separados por espacios |
| id | ProcessId y ThreadId propios, consultados por la ABI |
| info | Versión, conteos de PCB/threads, llamadas y reintentos/errores |
| mem | Páginas totales, libres y asignadas reales |
| sched | Estados de threads, ticks y frecuencia solicitada |
| touch /nombre | Crea un archivo RAMFS vacío |
| write /nombre [texto...] | Reemplaza todo el contenido; sin texto lo vacía |
| cat /nombre | Lee el archivo desde el inicio |
| ls | Lista los nombres/tamaños en orden de creación |
| exit [0..255] | Termina el thread de la shell con el código solicitado |

Los comandos distinguen mayúsculas. No hay comillas, escapes, pipes ni variables. A6 añade archivos RAMFS con límites explícitos.
No se simula un listado ps ni un control de políticas sin servicios que los implementen.
Los conteos y el timer se consultan por SystemInfo; sus valores no son constantes del prompt.

## Entrada y ejecución

Consola serie, ASCII imprimible, tabs normalizados a espacio, líneas de hasta 63 caracteres
y hasta cinco tokens incluido el nombre del comando. Backspace y DEL borran; CR/LF/CRLF
terminan una sola línea. Controles no soportados se ignoran. Al exceder la capacidad se
descarta la línea completa hasta el terminador, sin ejecutar un prefijo truncado.

Read/Write son no bloqueantes. La shell maneja Again y prefijos parciales en usuario;
PIT sigue preemptando. Esto es sondeo activo de un perfil educativo, no una espera bloqueante
ni una medición de rendimiento. La salida usa CRLF explícito. Un fallo de E/S distinto de
Again termina la shell con código 1; errores de comandos recuperables conservan el prompt.

## Imagen y límites

CMake compila un ELF de usuario separado con el mismo compilador nativo freestanding,
sin libc/RTTI/excepciones/SIMD. linker.ld fija entrada/código en 0x400000 y datos en 0x600000,
como B5. Objcopy extrae solo text/rodata, y el kernel incorpora esos bytes en una variante
shell. El linker rechaza código/rodata >4096 bytes, datos inicializados, GOT y constructores
globales; BSS admite hasta 4096 bytes y B5 pone sus páginas a cero. No se añade un loader ELF.

start.S verifica CPL 3 antes de llamar al C++. Los wrappers calls.hpp atraviesan int 0x80;
no se incluyen headers del kernel. user/runtime/memory.cpp aporta las operaciones de memoria
que puede emitir el compilador dentro de la propia imagen de usuario, sin llamar a libc.

`make run-shell` genera y ejecuta kernel_shell con entrada serie interactiva. `make run`
conserva la demo normal. Consultar [A5_RUNBOOK.md](../../docs/kernel/A5_RUNBOOK.md) para
regresión, artefactos y evidencia. J3 sigue pendiente de reproducción por otra integrante.

## Archivos A6

Ocho archivos de hasta 256 bytes en raíz, nombres ASCII de 1..31 caracteres. No hay
persistencia al reiniciar, directorios adicionales ni handles. La línea y los tokens
siguen limitados por A5, de modo que write desde el editor admite menos de 256 bytes.
Los servicios conservan el límite completo para otros programas de usuario. La shell
sigue dentro de una página RX. Ver A6_RUNBOOK; la aceptación B7 sigue pendiente.
