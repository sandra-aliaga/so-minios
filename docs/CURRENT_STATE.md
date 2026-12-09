# Estado actual

## Fase actual

A1/A2, B1/J1, B2/B3 y C0/A3 están integrados. PR #29/#30 añadieron contrato y cambio cooperativo, con base `35a6ddb`. J2 quedó integrado mediante PR #31 en `0180b43` y conecta process, Round Robin y contextos al kernel en las variantes `cooperative` y `preemptive`. La variante normal conserva la demo PIT. Consultar [J2_RUNBOOK.md](boot/J2_RUNBOOK.md) y [ADR-009](decisions/ADR-009-preemptive-runtime.md).

A4 quedó integrada mediante PR #32 en `2108362`, con la ABI int 0x80 aprobada;
consultar [A4_RUNBOOK.md](kernel/A4_RUNBOOK.md).

## Qué compila

`make check` compila todas las cabeceras públicas y ejecuta dieciséis suites host (validador, asignador físico, paginación, procesos, Round Robin, políticas FCFS/Lottery, preparación de contextos, recursos de tareas, ABI de usuario, monitor, recursos de procesos/threads, dispatcher de servicios, entrada/parser de shell, mutex, detección de interbloqueos y RAMFS); `make kernel` produce ELF64 ET_EXEC original desde 0xffffffff80000000 y verifica su layout. GCC 16.2.1, C++17 freestanding, sin libc/libstdc++ enlazadas, excepciones, RTTI, red zone, PIE ni SIMD. Reproducido también en Ubuntu 26.04 (WSL2) con g++-16 y g++-15. Las declaraciones `extern "C"` de símbolos de `linker.ld` o del Assembly deben quedar fuera de namespaces anónimos: dentro, GCC las mangla y el ELF no enlaza; el resultado depende de la versión del compilador (GCC PR c++/70476). clang-tidy analiza C/C++ y sus variantes; Assembly se verifica al ensamblar y ejecutar.

Los targets del kernel fijan `-march=x86-64 -mtune=generic` para no heredar instrucciones
como BMI2 del compilador host que `qemu64` no soporta. El límite SIMD por sí solo no fija
la ISA. Consultar ADR-005 y [CI.md](CI.md) para el diagnóstico observado en Ubuntu 26.04.

## Qué se ejecuta

`make run` muestra salida COM1 real en QEMU q35/TCG, una CPU, 256 MiB y OVMF. `make smoke` prueba dieciocho recorridos: comparativa de planificación (FCFS/RR/Lottery), detección de interbloqueos, mutex con contención real, shell C++ de usuario, servicios de usuario, threads de usuario, observación B4, modo usuario y llamadas, tareas cooperativas, tareas preemptivas, contextos cooperativos aislados, normal, magic inválido, mapa sin reserva, UD2, protección general, vector NMI por software y fallo de página. El caso normal comprueba memoria propia y diez ticks PIT; no demuestra tareas ni preempción. `make image` prepara carpeta EFI, no ISO. `make debug` configura QEMU pausado para GDB; no se afirma una sesión interactiva GDB probada.

## Subsistemas implementados

Entrada/adaptador Limine, diagnóstico IDT fatal mínimo, COM1, logger con sink reemplazable, pánico/invariantes, validador puro y runtime mínimo memcpy/memset. A2 añade GDT/TSS/IST propias, IRQ PIC y timer PIT. La entrada conserva inicialmente tablas y pila del loader; J1 las abandona antes de recuperar su memoria. B1/J1 añaden asignador físico y paginación propia. B2/B3 implementan lógica de procesos y selección RR probada en host; A3 ejecuta contextos cooperativos en una demo aislada. J2 conecta esos módulos en variantes reales con cooperación y preempción por timer. A4 añade ejecución CPL 3 aislada y frontera de llamadas de prueba; B5 añade PCB/threads de usuario con recursos acotados; B6 integra servicios mínimos y A5 añade la shell C++ CPL 3 en PR #37. D0/D1 integran el esqueleto UEFI y la carga del ELF; D2/D3 siguen pendientes de aceptación.

## Subsistemas con declaraciones iniciales

Layout compartido BootInfo; identificadores, estados y métricas de procesos; políticas, control y métricas del planificador; métricas de memoria, sincronización y llamadas; pánico, invariantes y registro. Las APIs de procesos y selección RR ya tienen implementaciones integradas para pruebas host; no deben confundirse con tareas ejecutadas en el kernel. ADR-008 acepta el contrato cooperativo; A3 lo implementa en arquitectura y lo consume desde una demo privada de core. J2 implementa la integración con procesos e IRQ conforme a ADR-009. Memoria y arranque sí tienen las implementaciones descritas arriba. Una declaración no es un servicio del kernel utilizable.

## Problemas conocidos

- Git y el hook ejecutable están inicializados; el usuario instaló el hook localmente. Esta sesión monta `.git` en solo lectura, así que las reinstalaciones requieren una terminal con escritura. Ambos hooks pasaron sobre archivos explícitos. La base ya está registrada en Git; `prek run --all-files` comprueba los archivos versionados. Las guías nuevas deben incluirse en el siguiente commit.
- El contrato v1 se probó mediante Limine; D0/D1 preparan y cargan el ELF, pero la transferencia UEFI propia y la comparación entre rutas siguen pendientes. El consumidor actual limita a 512 regiones y deja los opcionales sin publicar.
- La carpeta FAT/QEMU es un artefacto de desarrollo; el empaquetado portable sigue pendiente. La reproducción en Windows mediante WSL2 ya se verificó: los siete recorridos QEMU pasan con OVMF de Ubuntu 26.04.
- Sincronización, eventos de procesos y espera bloqueante siguen abiertos; B4 concreta instantáneas en una CPU y A4 la ABI de entrada; no pueden validarse mediante declaraciones.

## Ramas y áreas de trabajo

C0/A3 están integrados en `main` mediante PR #29/#30. J2 está integrado mediante PR #31; la rama `feature/user-entry` prepara A4 sobre `0180b43`. A es sandra-aliaga y B es KarlaBedregal; J2 es compartido. Los roles del loader siguen pendientes de vincular.

## Próximas tareas recomendadas

1. J3 queda aplazada en Backlog por indicación del usuario; PR #34 en borrador y reproducción por otra integrante pendiente.
2. B6 quedó integrada en PR #36 (`bd8a678`); A5 está implementada en PR #37; su revisión e integración se registran en GitHub. B7/B9 tienen PR pendientes de aceptación.
3. El equipo del loader debe validar el mismo ELF mediante su ruta propia.
4. Verificar protección y checks obligatorios de `main` según [CI.md](CI.md).

## Interfaces que deben preservarse

BootInfo independiente del loader; operaciones de hardware limitadas a arquitectura; estado bajo propiedad de procesos; separación entre política y mecanismo; monitor mediante APIs públicas; frontera de llamadas de usuario. Los contratos aceptados requieren cambios coordinados de documentación, consumidores y comprobaciones.

## Cambios recientes de arquitectura

Los ADRs aceptan kernel independiente monolítico modular x86-64, contrato independiente del loader y separación de política y mecanismo. ADR-004 fija UEFI/QEMU, una CPU, ELF64 estático con base superior, HHDM y memoria propia del OS. BootInfo v1 ocupa 128 bytes; el kernel recibe un puntero HHDM y sus campos de dirección permanecen físicos. Memoria tiene `include` y `src` junto a sus cuatro áreas para mantener headers públicos coherentes. La shell requiere ejecución de usuario y llamadas: la fase 6 prepara fronteras y la fase 7 completa esas bases.

## Idioma de documentación

Inicialmente se tradujeron los 23 README. El usuario aclaró después que toda la documentación debe estar en español para que el equipo pueda leerla. Ahora esta regla incluye guías, ADRs, contratos, planificación, plantillas y traspaso, actuales y futuros. Los identificadores, APIs y rutas permanecen en inglés. Los comentarios, docstrings y documentación de APIs se escriben en español. No se cambió código, ABI ni comportamiento de compilación.

## Convención de contribución

Asuntos y cuerpos de commit en español. Usar área de módulo o directorio y acción imperativa breve; añadir motivo, validación y referencias cuando ayuden. Consultar CONTRIBUTING.md. Se verificó el hook instalado por el usuario. La traducción solo cambia documentación.

## Hito del contrato de arranque

Se añadieron direct_map_offset, kernel_physical_base y kernel_byte_size; se conservaron los offsets anteriores y se amplió la propuesta v1 antes de su primera implementación. Se definieron `_start`, el puente a System V, el adaptador Limine, reservas contiguas, carga y `.bss`, y pruebas académicas de aceptación. Pasaron formato, compilación de headers, aserciones de ABI, análisis estático y ambos hooks; también se verificaron la tabla de offsets y los enlaces locales. No se implementaron loader ni kernel.

## Documentación dentro del código

Los comentarios, docstrings y documentación de APIs actuales y futuros se escriben en español natural con UTF-8. Se tradujeron las explicaciones de headers, scripts, compilación y ejemplos de las guías. Los identificadores, rutas y firmas siguen en inglés. Se aclaró que `A -> B` indica que A puede usar la API pública de B, no el orden de ejecución. No se modifica el comportamiento ni el ABI.

## Revisión de traducción y estructura

Tres agentes revisaron idioma, estructura y contrato de arranque. Se corrigieron expresiones poco claras, textos residuales en inglés y la omisión de headers de arquitectura en CMake. Una misma lista de raíces públicas sirve ahora para incluir y descubrir headers de todos los módulos con directorio include, incluidos arquitectura, IPC, monitor e interbloqueos. La guía de inicialización queda identificada como referencia histórica, con la fase de shell alineada con sus prerrequisitos. La revisión no encontró inconsistencias adicionales en el contrato; su ejecución real sigue pendiente. Pasaron formato, compilación, análisis estático y hooks. Una prueba temporal confirmó detección y compilación de headers en las cuatro raíces omitidas, con dependencias públicas entre ellas; los scripts también conservaron su fallo de fase 0, ahora en español.

## Plan paralelo y diagramas

Se registró la consigna de nueve requisitos y la entrega en la segunda semana de diciembre de 2026. El plan divide OS-A (plataforma) y OS-B (memoria/ejecución), define paquetes y puntos de integración y extiende el calendario hasta los entregables. Añade un hito base para esta semana sin prometer finalizar todo el OS. Los diagramas Mermaid describen comportamiento futuro y no acreditan implementaciones. Las fronteras nuevas de threads y scheduling siguen por concretar antes de cambiar APIs. No cambió lo que compila o se ejecuta.

## Guía de instalación del entorno

SETUP.md documenta herramientas, instalación para Ubuntu/Arch/Windows con WSL2, preparación de cada clon y hooks. Incluye versiones del entorno de comprobación actual y fuentes oficiales. Las recetas de otros sistemas y el arranque QEMU no se han ejecutado aquí; Limine, toolchain UEFI y empaquetado siguen por concretar en A1. No se instalaron paquetes ni cambió código.

## Tareas publicadas para A y B

El 2026-10-06 se crearon y verificaron 21 issues en sandra-aliaga/so-minios y se añadieron al Project mini-os-kanban. Hay 7 paquetes solo A, 9 solo B y 5 conjuntos; asignaciones, Persona, Priority y dependencias coinciden con el plan. Al crear el tablero se dejaron C0/A1/B1 Ready y los demás Backlog; consultar GitHub para estados posteriores. TASKS_INDEX.md enlaza los paquetes; TASK_WORKFLOW.md y CLAUDE.md facilitan contexto y actualización con gh. No se implementó código ni se marcaron tareas Done.

## Hito A1 real

Pasaron ELF, validador host, las cuatro pruebas QEMU y análisis estático. Los logs reales están en build/smoke; A1_RUNBOOK.md explica el código y límites. La reserva temporal de 32 KiB pertenece al adaptador y no implementa el asignador del OS. A1 se integró mediante PR #22.

## Hito A2

GDT/TSS propias, IST de NMI/doble fallo, retorno IRQ con registros preservados y controlador de ticks desacoplado. Política y restricciones en ADR-006. Se mantienen reservadas la pila y las tablas de páginas heredadas. A2 no implementa preempción de tareas.

Validación A2: pasaron `make test` (seis casos QEMU), `make format-check lint` y los hooks sobre archivos explícitos. El caso normal comprueba diez ticks, callback, parada y preservación de los 15 registros generales y CF. NMI se prueba por vector software; no hay prueba física de NMI ni doble fallo provocado.

## Hito B1/J1

Bitmap puro, resultados explícitos y pruebas host. J1 construye tablas 4 KiB y pila con guarda; conserva datos, elimina referencias Limine y recupera/sobrescribe páginas temporales antes de ejecutar ticks. ADR-007 concreta la parte de memoria de C0, pero contexto y tareas siguen pendientes. No se declara C0 completo.

Validación B1/J1: `make test` pasó tres suites host, ELF y siete recorridos QEMU. Pasaron formato y lint. El recorrido normal siguió con diez ticks después de recuperar y sobrescribir páginas temporales; protección general, vector NMI y fallo de página también funcionan después del reemplazo. No se afirma soporte SMP, procesos de usuario ni prueba del loader propio.

## Validación continua

El workflow de [CI.md](CI.md) comprueba formato, contratos, suites host, ELF, análisis y quince recorridos QEMU en compilaciones limpias con GCC 13/14. Análisis usa Ubuntu 24.04; arranque usa Ubuntu 26.04 con QEMU reciente. El perfil requiere QEMU 9.0 o posterior por la corrección de IRQ PIC con APIC globalmente desactivado. Se reprodujo el bloqueo de QEMU 8.2 y el éxito con QEMU 11.1 usando el mismo ELF de GCC 14 y firmware. Los resultados remotos deben consultarse en los checks del commit publicado. CI conserva ELF y logs como artefactos; la protección de `main` requiere configurar ambos checks como obligatorios en GitHub.

## B2/B3 integrados y correcciones de validación

Las PRs #25/#26 se integraron y conservan su historia de correcciones de CI. `host_checks` construye las suites nuevas antes de CTest. B3 consulta el conteo ejecutable actual de `process`; `context_switches` conserva su nombre y cuenta selecciones exitosas hasta concretar C0/J2. La prueba de regresión falla con la caché antigua y pasa tras la corrección.

Validación local de B3 corregido: formato, cinco suites host desde cero, ELF, análisis estático, siete recorridos QEMU y ambos hooks. Esto no acredita todavía ejecución de tareas ni los jobs GCC 13/14 de GitHub.

## A3 en revisión: cooperación de contextos (2026-10-17)

C0 se publica en PR #29. A3 implementa preparación y cambio de contexto en arquitectura,
con un frame inicial comprobado y un trampolín que transfiere la terminación al dispatcher.
La variante aislada usa dos pilas estáticas de 16 KiB sin guarda, con canarios; no enlaza
process/scheduler al kernel ni modifica el callback PIT.

Validación local: formato, seis suites host, ELF, análisis estático, ambos hooks y ocho
recorridos QEMU, incluido el marcador
`MINIOS_CONTEXT_OK tasks=2 turns=16 dispatches=18 registers=ok if=0 df=0 stack=ok returned=2`.
El entorno usa GCC 16.2.1 y QEMU 11.1.2; consultar [A3_RUNBOOK.md](boot/A3_RUNBOOK.md).
La aprobación e integración de las PR y los checks remotos se verifican en GitHub;
esta evidencia local no acredita todavía J2 ni los runners de CI.

## J2 integrado y aceptado (2026-10-22)

Process posee recursos estáticos de tareas y rechaza liberar su pila mientras estén en
Running. El coordinador aplica estados y liberación después de volver a su pila; RR
selecciona por la API pública. El PIT solo entrega ticks. El hook posterior al EOI
suspende la continuación manteniendo vivo el frame IRQ completo y reanuda con `iretq`.

Las demos QEMU de cooperación e IRQ pasaron localmente: la primera comprueba turnos,
bloqueo/despertar, idle y dos terminaciones; la segunda comprueba una tarea sin yield,
preservación de registros y dos terminaciones. La suite host nueva comprueba capacidad,
errores, recursos y rechazo de terminación en Running. Los resultados completos y CI se
registran en la PR; no se presenta una variante cooperativa como preempción terminada.

La primera integración detectó inicialización global dinámica de RR sin runtime C++;
se sustituyó por selección explícita y el linker rechaza constructores globales.
Pilas estáticas sin guarda, una CPU y el espacio de direcciones compartido siguen
siendo límites del perfil; no hay aislamiento de usuario ni validación del loader propio.

Validación de esta rama: formato, siete suites host, ELF, diez recorridos QEMU y ambos
hooks pasaron localmente con GCC 16.2.1 y QEMU 11.1.2. El análisis y los checks remotos
se informan en la PR. Una ejecución local no acredita los runners GCC 13/14.

Aceptación J2: los cuatro criterios del issue #9 están comprobados por las demos de
cooperación/preempción y la regresión; PR #31 integrada e issue cerrado, Project Done.
CI del commit de merge `0180b43` pasó ambos jobs. A4 usa `int 0x80` por acuerdo explícito
del usuario el 2026-10-22; no representa un dispatcher de servicios B6.

## A4: modo usuario integrado (2026-10-23)

La rama `feature/user-entry` añade GDT de usuario, TSS.RSP0 y puerta DPL 3 en vector 0x80.
El programa Assembly entra en CPL 3 con código RX y pila RW/NX, conserva registros/flags
en llamadas y vuelve al supervisor al terminar. Siete casos de fallo de usuario prueban
recuperación y validación del retorno, manteniendo fatales los fallos de kernel.
El callback de prueba no es un dispatcher B6; no se conectan procesos de usuario a J2.
Consultar [ADR-010](decisions/ADR-010-user-entry-and-call-abi.md) y
[A4_RUNBOOK.md](kernel/A4_RUNBOOK.md). El kernel normal conserva la demo PIT; A4 utiliza
una variante propia. Las páginas de usuario permanecen asignadas toda la demo y la pila
de privilegios es estática con canarios; no se afirma gestión completa B5.

Validación A4 local: ocho suites host, ELF, once recorridos QEMU, formato, análisis
estático y ambos hooks. Se reprodujo con GCC 16.2.1 y QEMU 11.1.2. Los checks del commit
publicado deben consultarse en la PR; este resultado local no acredita por sí solo CI.

## B4: observación de ejecución para revisión

`feature/kernel-demo` añade instantáneas públicas coherentes de memoria física, procesos,
selección RR, ejecución y timer. La captura conserva IF, admite hasta 32 IDs y no hace
salida. El presentador posterior devuelve errores de argumentos/sink sin pánico; COM1
expone `try_write` sin cambiar los consumidores existentes. Ver ADR-011 y
[el procedimiento B4](experiments/B4_OBSERVATION.md).

La variante `observe` recorre ocho puntos con dos tareas reales: Runnable/Running,
bloqueo/despertar explícito, sueño de dos ticks con idle, retorno y liberación de una
página. Compara deltas y contadores contra la carga conocida. No es shell ni comparación
de rendimiento. Su aceptación e integración se registran en la PR/Project.

Validación B4 local: nueve suites host, ELF, doce recorridos QEMU, formato y ambos hooks
pasaron con GCC 16.2.1 y QEMU 11.1.2. La demo observe se repitió en una VM nueva con
el mismo oráculo de estados/contadores. Los resultados del análisis estático y de los
checks GCC 13/14 se registran en la PR, sin equiparar ejecución local y CI.

## B5: separación de PCB y threads integrada

ADR-012 fue aceptado por el usuario antes de implementar. ProcessId y ThreadId son tipos
incompatibles; el PCB posee el espacio/páginas y cuenta threads/préstamos, mientras cada
thread posee estado, contexto y pilas propios. RR y el runtime planifican ThreadId.
La captura B4 distingue métricas de procesos y estados de threads. No se expone PCB mutable.

El perfil de usuario prepara una raíz propia con mitad alta supervisora prestada, código
RX, datos y pilas RW/NX. El coordinador selecciona CR3/UserContext/TSS.RSP0 por thread;
retorna al supervisor antes de liberar. La demo threads ejecuta dos threads CPL 3 del
mismo proceso, prueba preempción sin yield, datos compartidos y fallo local del primero
con supervivencia del segundo. Otro proceso no ejecutado demuestra raíces/páginas distintas.
La liberación final vuelve al baseline de páginas; threads/préstamos o CR3 activo impiden
liberar el PCB. Ver [B5_RUNBOOK.md](kernel/B5_RUNBOOK.md) para límites y reproducción.

B5 sigue limitado a una CPU, 32 PCB/threads globales, 1..8 slots de usuario por proceso,
imágenes integradas de una página y pilas estáticas kernel/privilegio sin guarda. Los slots
y páginas de usuario se retienen hasta destruir el PCB. No hay creación durante run_tasks,
fork, ELF de usuario, FPU/SIMD, servicios B6 ni shell. J3 no queda aceptado por estos checks.

Validación B5 local: formato fijado a CI (clang-format 22.1.8/Ruff 0.16.4), diez suites
host, ELF, trece recorridos QEMU y ambos hooks correctos con GCC 16.2.1/QEMU 11.1.2.
La suite de recursos comprueba agotamiento de PCB y reversión de páginas/tablas; la demo
CPL 3 prueba dos threads reales y recuperación del baseline físico. Los resultados de
análisis estático y checks remotos se registran en la PR, separados de esta ejecución.

## B6: servicios mínimos integrados

Sobre B5 integrada (`cbab9e2`), feature/syscall-dispatch publica seis servicios por
int 0x80: Read/Write de consola, Exit del thread, ProcessId, ThreadId y SystemInfo.
Los IDs/errores/layout viven en shared, separados de BootInfo. El dispatcher resuelve
el PCB desde el thread actual y valida reservas, descriptores, longitudes y todas las
páginas/permisos antes de copiar o consumir entrada. Máximo 256 bytes por transferencia.

La consola COM1 es no bloqueante y de bytes crudos: admite prefijos parciales y Again/Io.
Los handlers conservan IF=0 y no esperan ni cambian contexto. Exit usa Stop y deja la
liberación al runtime. Las métricas cuentan llamadas/resultados negativos globales y
por servicio; SystemInfo es una copia de 112 bytes sin direcciones privadas. Ver ADR-013
y [B6_RUNBOOK.md](kernel/B6_RUNBOOK.md) para números, validación, errores y límites.

La variante syscalls prueba servicios reales desde CPL 3 y lee una Z enviada a QEMU por
el runner, después de solicitar entrada desde usuario. Host comprueba errores/copia y
compila wrappers sin ejecutarlos. A5 (shell/parser/edición), espera bloqueante, teclado,
servicios de archivos, creación/wait de procesos y POSIX completo siguen pendientes.
J3 permanece aplazada; estos checks no acreditan reproducción por otra integrante.

Validación B6 local: once suites host, comprobación del ELF, catorce recorridos QEMU,
compilación aislada de wrappers, formato fijado a CI y ambos hooks correctos. La entrada
serial de syscalls se envió desde el runner después del marcador de disponibilidad del
usuario. Los resultados de análisis y checks remotos se registran en la PR; no se equiparan
las pruebas host/modeladas con ejecución de UART/CPL 3 ni con reproducción humana de J3.

## A5: shell C++ implementada y validada (PR #37)

A5 compila un ejecutable de usuario separado y lo incorpora como imagen de una página
RX bajo el perfil B5. El kernel prepara el proceso; parser, edición y presentación corren
en CPL 3 y solo usan wrappers B6. Los comandos help, echo, id, info, mem, sched y exit
responden a entrada real, con límites de línea/tokens y errores recuperables. El linker
verifica el layout; no se añade loader ELF general ni cambia el toolchain del kernel.

La variante shell conversa por COM1, maneja Again/parciales en usuario, verifica CPL 3
al entrar y devuelve recursos al terminar. make run-shell permite el uso interactivo;
make run conserva la demo normal. El runner prueba conversación, métricas, edición,
errores y exit con datos realmente enviados a QEMU. Ver [A5_RUNBOOK.md](kernel/A5_RUNBOOK.md)
y ADR-014. No hay VFS/comandos de archivos antes de A6, teclado, espera bloqueante ni
shell de kernel. La reproducción por otra integrante de J3 permanece aplazada.

Validación local A5: `make test` pasó las doce suites host, ELF del kernel y quince
recorridos QEMU. La imagen de usuario inspeccionada es ET_EXEC, entrada 0x400000 y
2384 bytes de text/rodata RX con GCC 16.2.1. El tamaño es evidencia local; cada build
aplica su propio límite de 4096 bytes. El log de shell termina con MINIOS_SHELL_OK
después de verificar comandos y exit 7. Los resultados de análisis, hooks y CI se
registran en la PR, separados de la reproducción humana pendiente de J3.

### Revisión de integración de A5 (2026-11-28)

La rama de A5 incorpora main e98153f, conservando ADR-014 y ADR-015. D0/D1 ya están
integrados; el loader propio carga el ELF y se detiene en el stub D2. La shell se prueba
por la ruta Limine vigente; no acredita transferencia al kernel por el loader propio.
La aceptación y el merge de A5 se consultan en PR #37 e issue #15. B7/B8/B9 y D2/D3
conservan su validación pendiente; A6 requiere A5 y B7 aceptadas. J3 permanece pendiente
de reproducción humana, aunque el tablero actualmente la muestra Ready.

## Corrección B7 (2026-12-02)

B7 incorpora main/A5 y sustituye el bloqueo de estado sin suspensión por una espera
real en el coordinador. Nuevos errores de identidad/contexto y try_lock no bloqueante;
destroy rechaza mutex poseído. Leer ADR-017 y B7_RUNBOOK antes de integrar B8/A6.
Regresión ampliada: trece suites host y dieciséis variantes QEMU. La aceptación de B7
y sus dependencias se registra en PR/Project; J3 sigue pendiente de reproducción humana.

## D2/D3: transferencia del loader propio e integración en QEMU

`boot/custom/src/transfer.c` implementa la transferencia completa según el contrato v1:
tablas de páginas de cuatro niveles con páginas de 4 KiB y permisos por segmento de D1,
reservas previas a `GetMemoryMap`, ordenación/fusión del mapa con separación de la región
`Kernel`, mapeo HHDM y mapeo en identidad del código de transición y pila, página de
`BootInfo` a cero, activación de `EFER.NXE`, anulación de `LDTR` (`lldt`) y salto con
registros fijos.

Para D3, se eliminó la comprobación duplicada de cabecera en `boot/custom/src/elf_image.c`
y se incorporaron pruebas negativas condicionales de contrato (`LOADER_BAD_MAGIC` y
`LOADER_BAD_MAP`) en `boot/custom/src/transfer.c`. `boot/custom/run.py` prepara una carpeta
EFI propia y ejecuta QEMU con el perfil del proyecto (`q35`, TCG, una CPU, 256 MiB y
OVMF por `pflash`) sin modificar `scripts/prepare_image.py` ni `scripts/qemu.py`,
conectado mediante `bootloader-custom`, `image-custom` y `run-custom` en `Makefile`.

[D3_RUNBOOK.md](boot/D3_RUNBOOK.md) recoge los logs COM1 de las doce variantes del kernel
arrancadas por la ruta propia en Ubuntu 26.04 (clang/lld 21.1.8 y QEMU 10.2.1); quedan
pendientes el log de referencia de Limine para completar la comparativa lado a lado, la
evaluación de documentar `LDTR` en el contrato de arranque y la validación de CI.

## B8: detección de interbloqueos integrada (PR #39)

`kernel/deadlock` detecta ciclos sobre el grafo de espera real que publica
`sync::get_wait_edges` (arcos `{waiter, holder, resource}` y conteo `{written, total}`).
`DeadlockResult.incomplete` evita afirmar "sin ciclo" con datos parciales. La variante QEMU
`deadlock` crea dos tareas que adquieren M1/M2 en orden inverso, comprueba el ciclo exacto,
lo imprime y se detiene sin recuperar; el reinicio controlado es una VM nueva. Suites host:
`deadlock_detect` (arcos reales y grafos sintéticos). Ver
[B8_DEADLOCK.md](experiments/B8_DEADLOCK.md). Integrado en `main` tras B7 (PR #38).

## A6: VFS/RAMFS e integración con B7 para revisión (2026-12-09)

Sobre `main` con D2/D3, B7 (PR #38) y B8 (PR #39) integrados, `feature/vfs-ramfs` (PR #49)
implementa el perfil ADR-016: raíz RAMFS de ocho archivos de hasta 256 bytes, nombres ASCII
de hasta 31 caracteres y operaciones VFS separadas del backend. La memoria se recibe por
callbacks conectados a páginas públicas por core; no hay heap propio ni acceso a hardware
desde `fs`.

Los servicios FileCreate/Read/Write/List usan números 6..9 sin cambiar los seis de B6.
Validan longitudes, reservas y rangos/permisos completos, copian datos fuera del bloqueo y
protegen cada operación VFS mediante el mutex público de B7 (`sync::try_lock_mutex` y
`sync::unlock_mutex`, IF=0 no bloqueante, retornando `Again` ante contención según ADR-017
y `B7_RUNBOOK.md`). `DirectoryEntry` es un contrato compartido de 40 bytes sin direcciones
privadas. `touch/write/cat/ls` ejecutan operaciones reales desde la shell CPL 3; `write`
reemplaza el archivo completo y RAMFS no persiste al reiniciar. Consultar
[A6_RUNBOOK.md](kernel/A6_RUNBOOK.md). J3 sigue pendiente de reproducción humana.

Validación local A6: `make format-check`, `make check` (quince suites host, incluidas
`ramfs` y `syscall_dispatch` con verificación de adquisiciones del mutex sin suspender),
ELF normal y los diecisiete recorridos QEMU (incluida la conversación de archivos en
`shell` con verificación de métricas `sync` y retorno al baseline físico tras `unmount`).
La imagen `user-shell.bin` ocupa 3480 bytes con GCC 16.2.1 (límite 4096 bytes). La prueba
de agotamiento de memoria es inyección host; no se afirma agotamiento real de RAM en QEMU.
Análisis estático, hooks y checks GCC 13/14 se registran en PR #49.

## B9: FCFS no preemptivo, Lottery y comparativa reproducible (PR #40)

`kernel/scheduler` incorpora `Fcfs` (`preempts_on_quantum = false`) y `Lottery`
(`preempts_on_quantum = true`, xorshift64 con semilla configurable), junto con
`active_policy_preempts()`, `set_random_seed()` y `reset_metrics()`. `runtime.cpp` consulta
`active_policy_preempts()` al retornar de IRQ para no preemptar FCFS por quantum.

La variante QEMU `compare` (`benchmarks/scheduler/comparison_demo.cpp`) ejecuta la misma carga
de tres tareas CPU-bound (`{10, 3, 3}` ticks activos, PIT 100 Hz, `quantum = 3`, semilla fija
`0x5eed1234cafe9001`) bajo FCFS, Round Robin y Lottery, reiniciando contadores entre corridas.
Comprueba FCFS con `preemptions = 0` y efecto convoy (`order = 0,1,2`), frente a Round Robin
con preempción real, menor tiempo de respuesta total y finalización anticipada de las tareas
cortas (`order = 1,2,0`). Ver [B9_SCHEDULER_COMPARISON.md](experiments/B9_SCHEDULER_COMPARISON.md).
