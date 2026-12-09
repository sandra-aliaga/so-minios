# Traspaso entre agentes

## Primeros pasos

Leer, en orden, los siguientes archivos desde la raíz del repositorio: `README.md`, `docs/CURRENT_STATE.md`, `docs/architecture/overview.md`, `docs/architecture/dependencies.md`, `docs/decisions/`, `CONTRIBUTING.md`, `AGENTS.md` y el README del módulo afectado. Para arranque, leer además ambos documentos de `docs/boot/`. Para planificación, leer ADR-003.

## Arquitectura y fase

MiniOS es un kernel educativo original x86-64, monolítico modular, en C++ y Assembly, previsto para QEMU. No copiar código xv6. A1/A2 y B1/J1 están integrados: entrada ELF/Limine, BootInfo, COM1, GDT/IDT/TSS/IST, timer, asignador físico y tablas/pila propias. PR #28 corrige el enlace de símbolos y registra reproducción en WSL2. B2/B3 están integrados mediante PR #25/#26; J2 conecta su lógica al ejecutable en las variantes de cooperación y preempción. ADR-008 tiene D1–D6 aceptados para C0 y declara el contrato público de contextos de A3. A3 implementa ese contrato en una demo aislada de dos pilas estáticas; consultar `docs/boot/A3_RUNBOOK.md`. A4 está integrada en PR #32 (`2108362`). El loader propio sigue pendiente; A4 añade un programa de prueba CPL 3 según ADR-010, sin procesos B5 ni servicios B6; J2 añade contadores de despachos y preempciones. El estado y las comprobaciones verificadas están en `docs/CURRENT_STATE.md`.

## APIs públicas

| Header desde la raíz | Frontera declarada |
|---|---|
| shared/include/minios/boot/boot_info.hpp | ABI v1 aceptado de 128 bytes: campos físicos, argumento HHDM, offset y reserva de imagen |
| kernel/process/include/minios/process/process.hpp | PCB, ProcessId, recursos y referencias B5 |
| kernel/process/include/minios/process/thread.hpp | ThreadId, estados, transiciones, snapshots y candidatos ejecutables |
| kernel/scheduler/include/minios/scheduler/scheduler_policy.hpp | PolicyId, candidatos inmutables y callback de selección |
| kernel/scheduler/include/minios/scheduler/scheduler.hpp | Selección lógica schedule y control de política B3; no cambia contexto |
| kernel/scheduler/include/minios/scheduler/metrics.hpp | Observación SchedulerMetrics |
| kernel/memory/include/minios/memory/metrics.hpp | Observación MemoryMetrics |
| kernel/sync/include/minios/sync/metrics.hpp | Observación SyncMetrics |
| kernel/syscall/include/minios/syscall/metrics.hpp | Observación SyscallMetrics |
| kernel/core/include/minios/core/panic.hpp | Declaraciones centrales de pánico e invariantes |
| kernel/core/include/minios/core/config.hpp | Valores educativos provisionales de compilación |
| kernel/debug/include/minios/debug/log.hpp | Severidad y registro independiente del dispositivo |

Estas APIs C++ son internas del kernel, no una ABI de llamadas de usuario. Las métricas son instantáneas por valor sin referencias privadas. Todos los contadores son uint64; acordar unidades, desbordamiento, coherencia, bloqueos y precondiciones de inicialización antes de implementar. Los conteos representan eventos u objetos según su nombre. La demo PIT solicita 100 Hz, aproximados por divisor; J2 integra quantum y preempción en su variante propia; la variante normal solo demuestra ticks.

Los callbacks de políticas toman prestados los candidatos durante la selección, devuelven un ID elegible o cero y no pueden esperar, asignar memoria, acceder a hardware ni modificar procesos. Esta propuesta usa selectores sin estado: el mecanismo aporta orden y el llamador aporta aleatoriedad. B2 actualiza `ready_sequence` al activar o ceder una tarea; RR elige la secuencia menor. Acordar la validación de tickets antes de implementar Lottery. El callback no realiza cambio de contexto.

## Invariantes importantes

Mantener instrucciones de CPU y registros en `kernel/arch/x86_64`. Procesos posee el ciclo de vida; el planificador selecciona, sin modificar PCB directamente. Las tareas bloqueadas no permanecen en colas ejecutables. Las páginas libres y asignadas son conjuntos disjuntos. No recuperar datos reservados de transferencia mientras sigan vivos. Los controles pasan por APIs responsables y la observación no escribe estado privado. El usuario emplea la futura frontera de llamadas, no headers del kernel.

## Convenciones y errores

Toda la documentación Markdown, actual y futura, y todos los mensajes de commit se escriben en español. Los identificadores, APIs y rutas permanecen en inglés. Los comentarios, docstrings y documentación de APIs se escriben en español. Los asuntos de commit usan área de módulo o directorio y acción imperativa en español; consultar CONTRIBUTING.md para cuerpo y trazabilidad.

Usar `snake_case` para archivos, funciones y variables; `PascalCase` para tipos; `kPascalCase` para constantes y `_` final en miembros privados. Headers públicos en `include/minios`, implementación privada en `src`. El kernel usa C++17 y GCC freestanding; consultar ADR-005. Respetar `.clang-format`, `.clang-tidy` y los hooks.

La falta de recursos y las solicitudes inválidas necesitan errores explícitos. Los fallos de inicialización necesitan diagnósticos controlados; reservar pánico para estados que no puedan continuar o invariantes rotas. Pánico y registro ya tienen implementación temprana. Documentar bloqueos y su orden, interrupciones, obligaciones del llamador, esperas y propiedad antes de introducir estado mutable compartido. Un arranque de una CPU no demuestra seguridad SMP.

## Compilación y pruebas

Ejecutar desde la raíz `make format`, `make format-check`, `make check` y `make lint`. Requisitos: Make, CMake, equipo x86-64 con GCC/Clang y headers C++17, Python 3, clang-format, clang-tidy y Ruff. Se compilan headers por separado en modo freestanding y se comprueban offsets y tamaños de arranque. Las pruebas host integradas están en `tests/contracts`, `tests/memory`, `tests/scheduler`, `tests/integration`, `tests/syscall` y `tests/monitor`. B4 añade una demo de corrección bajo benchmarks/scheduler. `make test` comprueba contratos, suites host, ELF y quince arranques QEMU. `make check` construye `host_checks`; registrar allí las dependencias de cada suite nueva. Consultar [CI.md](CI.md) para el workflow y su activación en GitHub. `linker.ld` fija el layout ejecutable; consultar A1_RUNBOOK.md.

El usuario inicializó Git en `main` y registró la base inicial. Instaló el hook local `.git/hooks/pre-commit`, cuya existencia y permiso de ejecución se verificaron. Esta sesión monta `.git` en solo lectura: reinstalar con `make hooks` desde una terminal local con escritura. Ambos hooks pasaron con `prek run --files` sobre los archivos C++/Python, CMakeLists.txt y Makefile, usando `PREK_HOME=/tmp/minios-prek` para la caché. `--all-files` solo comprueba archivos registrados; las guías nuevas necesitan commit para entrar en esa comprobación.

## Trabajo independiente y decisiones pendientes

`boot/custom` y el adaptador Limine de arquitectura pueden avanzar por separado usando BootInfo v1 y el perfil de ADR-004. La entrada común es `_start`; Limine usa su solicitud Entry Point para entrar al adaptador `limine_entry`, que normaliza el contrato antes de saltar a `_start`. Los subsistemas genéricos pueden preparar diseños acotados y pruebas de lógica pura contra contratos documentados; ningún módulo inventa estructuras de otro responsable. Acordar archivos antes de editar en paralelo. Las funciones superiores requieren mecanismos inferiores; no implementar planificación completa antes del cambio de contexto.

C0/A3 están integrados por PR #29/#30. J2 conecta B2/B3 al ejecutable con cooperación, bloqueo/despertar e idle y preempción al retorno de IRQ; consultar ADR-009 y J2_RUNBOOK. J2 quedó integrado en PR #31 y aceptado; pendiente: loader propio, servicios B6, sincronización y experimentos. B4 añade observación acotada en una CPU con IRQ suspendidas según ADR-011. El timer ya está integrado y PR #28 registra reproducción en WSL2. Registrar decisiones en ADRs, no ocultarlas en código. Actualizar CURRENT_STATE.md después de cada hito relevante.

## Perfil de arranque aceptado

UEFI x86-64 en QEMU q35, una CPU, ELF64 ET_EXEC desde `0xffffffff80000000`, reserva física contigua elegida por el loader y HHDM con offset variable comunicado. Base de páginas 4 KiB; cuatro niveles. `_start` recibe RDI virtual y RSP alineado a 16 al saltar; llama a C++ con System V. El kernel construye asignador, pila y tablas propios antes de recuperar datos del loader. Leer ambos contratos y ADR-004; ADR-005 y A1_RUNBOOK.md registran las dependencias y el entorno de compilación. No añadir campos de procesos o filesystem a BootInfo.

## Plan de trabajo del equipo

La entrega es en la segunda semana de diciembre de 2026. Leer docs/COURSE_REQUIREMENTS.md y docs/OS_WORK_PLAN.md desde la raíz para elegir un paquete; el plan usa OS-A para plataforma y OS-B para memoria y ejecución y cambia deliberadamente el reparto posterior. No asumir que la meta interna de adelantar trabajo esta semana equivale a terminar todos los módulos. Los nueve requisitos, incluidos threads, sincronización y deadlocks, tienen hitos posteriores. Los diagramas de docs/architecture/diagrams.md son comportamiento esperado. Las APIs nuevas de threads, timer, procesos y mapeos se acuerdan antes de implementarlas; las figuras no cambian los headers actuales.

## Instalación en máquinas del equipo

La guía docs/SETUP.md indica instalación y primera comprobación por integrante, con rutas Ubuntu, Arch y Windows/WSL2. A1_RUNBOOK.md detalla la generación de imagen y las pruebas reales de A1.

## Continuar desde GitHub

Consultar docs/TASK_WORKFLOW.md y el issue elegido del Project mini-os-kanban. A es sandra-aliaga y B KarlaBedregal; C0 es #1, A1 #2 y B1 #3. El resto está enlazado en TASKS_INDEX.md. Obtener el cuerpo con gh issue view, revisar prerrequisitos y actualizar estados con evidencia; no cargar los 21 cuerpos en cada sesión. La guía del Project permite seguir ese flujo con tareas y dependencias explícitas.

## Continuar después de A1

Leer docs/boot/A1_RUNBOOK.md y CURRENT_STATE antes de usar las afirmaciones históricas de fase 0 de este documento. A1 ya genera ELF y entra por Limine con COM1; make check/kernel/smoke reproducen validación. La API BootInfo no cambió. B puede empezar su asignador sobre el mapa normalizado, manteniendo todas las reservas temporales hasta reemplazar referencias. A2 añade timer; procesos y planificación siguen pendientes.

## Continuar después de A2

A1 integrado en PR #22. Consultar A2_RUNBOOK.md y ADR-006: GDT/TSS/IST, IRQ y timer ya implementados; validar el estado del issue #4 antes de asumir integración. Timer expone callback con IF=0, sin dependencia del planificador; no realiza cambio de tarea. Pila principal y paginación heredadas siguen reservadas.

## Continuar después de B1/J1

Consultar J1_RUNBOOK.md y ADR-007. El bitmap permanece en Kernel; solo operar memoria de manera serializada (IF=0 en una CPU). La entrada ya abandona tablas/pila heredadas y recupera BootloaderReclaimable después de copiar datos y eliminar respuestas Limine. `boot_snapshot` conserva un mapa histórico, no la lista libre. C0/A3 y J2 están integrados. B2/B3 tienen lógica host y J2 la conecta al ejecutable; usar ADR-008, cuyos acuerdos D1–D6 ya están aprobados, para los contratos de A3/J2.

## Continuar después de J2

Leer ADR-009 y J2_RUNBOOK. Los recursos/contextos pertenecen a process; el coordinador
usa APIs públicas y una pila propia. No liberar una pila Running, no mezclar tareas
externas al runtime y no cambiar de pila desde el callback PIT. La única ruta IRQ
permitida es el hook posterior al EOI con frame completo retenido. Las operaciones de
B2/B3 siguen requiriendo IF=0. Los checks de J2 tenían siete suites host y diez recorridos; A4 amplía a ocho y once.

## Continuar después de A4

La ABI int 0x80 está aprobada: RAX número/resultado, seis argumentos en
RDI/RSI/RDX/R10/R8/R9. B6 consume CallRequest por callback sin frame mutable ni PCB.
Leer ADR-010 antes de integrar B5/B6: el perfil de usuario actual usa mapeos fijos, una
pila de privilegios estática y no comparte ejecución con J2. No convertir los handlers
de prueba en servicios reales ni liberar páginas todavía mapeadas. PagePermissions.user
es false por defecto para consumidores existentes; los mapeos se construyen inactivos.

## Continuar después de B4

Leer ADR-011 y docs/experiments/B4_OBSERVATION.md. El monitor captura solo por APIs
públicas y no posee procesos ni recursos. Los IDs de filas se seleccionan explícitamente;
los agregados siguen siendo globales. No imprimir durante la captura ni asumir soporte
SMP. La variante observe comprueba ocho instantáneas y cinco despachos con dos tareas.
Nueve suites host y doce recorridos forman la validación ampliada. B4 está integrada mediante PR #33;
J3 necesita también reproducción por otra persona antes de aceptarse. No confundir esta
demo cooperativa con comparación de políticas o soporte de procesos de usuario.

## B5: contrato acordado e implementación

[ADR-012](decisions/ADR-012-process-thread-ownership.md) propone separar recursos del
proceso y ejecución por ThreadId, con memoria compartida y pilas/contextos propios.
La integración CPL 3 necesita sustituir el estado y pila de privilegios únicos de A4;
no usar run_user con timer concurrente bajo su contrato actual. El usuario aprobó este contrato antes de implementar.
B5 añade PCB/threads, espacios propios y una demo CPL 3; su aceptación sigue pendiente
de revisión. Seguir B5_RUNBOOK para el estado vigente; el perfil aislado A4 se conserva.

B5 migra APIs de estado/candidatos a thread.hpp y ThreadId; ProcessId identifica al PCB
propietario. No usar ProcessId en schedule ni convertir IDs por conveniencia. Consultar
ADR-012 y B5_RUNBOOK antes de ampliar memoria, contextos o B6. Diez suites host y trece
recorridos forman la validación ampliada. La reproducción de otra integrante para J3
sigue pendiente en PR #34; no cerrarla por CI o por esta implementación.

## Continuar después de B6

B5 está integrada en PR #35 (`cbab9e2`). B6 publica el contrato de servicios en services.hpp
/service_numbers.h y wrappers en user/include. Leer ADR-013 y B6_RUNBOOK antes de A5.
Consola cruda no bloqueante, transferencias <=256 bytes, Again/prefijos parciales y Exit
del thread vía Stop. Los argumentos reservados deben ser cero. SystemInfo no contiene
punteros de kernel. El callback no bloquea ni cambia contexto. Process/memory validan
y copian páginas completas con IF=0; no sustituirlo por casts de direcciones del usuario.

Once suites host y catorce recorridos QEMU forman la regresión ampliada; user_api_checks
solo compila wrappers. El caso syscalls recibe entrada real del runner después de
MINIOS_SYSCALL_INPUT_READY. B6 por sí sola no incluye shell ni lectura bloqueante;
la shell llega en A5, descrita a continuación.
J3 permanece pendiente en Backlog, PR #34 borrador, por decisión del usuario. No cerrarla
por CI o por las demos nuevas. B7/B9 pueden avanzar independientemente según sus issues.

## Continuar después de A5

B6 está integrada en PR #36 (`bd8a678`). A5 usa user/shell en CPL 3 con servicios B6,
no un parser del kernel. Leer ADR-014 y A5_RUNBOOK para layout, comandos y límites.
La imagen C++ se construye como ELF nativo freestanding y se incorpora como text/rodata
plana; no se implementa carga ELF dinámica. make check debe construir user_shell_image
antes de dar por verificada una compilación limpia. El linker limita RX a 4096 bytes,
rechaza datos inicializados/GOT/constructores y permite BSS dentro de la página B5.

Doce suites host y quince recorridos QEMU forman la regresión ampliada. La sesión shell
manda comandos reales y valida métricas/errores/edición. make run-shell usa COM1 interactiva;
make run conserva la demo PIT normal. J3 sigue Backlog/PR #34 borrador. A6 necesita también
B7; no confundir shell disponible con filesystem, sincronización o loader terminados.

## Revisión de integración de A5 (2026-11-28)

PR #37 incorpora main e98153f y conserva ambos ADRs 014/015. Usar los checks del nuevo
commit, no los de octubre. D0/D1 están integrados; transfer_to_kernel sigue siendo un
stub en main. Los recorridos shell son por Limine. El estado de aceptación de A5 está en
PR #37/issue #15. B7/B8/B9 y D2/D3 siguen pendientes de revisión; no aceptarlas por sus
pruebas host ni cerrar J3 por CI. J3 figura Ready en el tablero y no tiene reproducción
humana registrada. A6 depende también de B7.

## Corrección B7 (2026-12-02)

B7 incorpora main/A5 y sustituye el bloqueo de estado sin suspensión por una espera
real en el coordinador. Nuevos errores de identidad/contexto y try_lock no bloqueante;
destroy rechaza mutex poseído. Leer ADR-017 y B7_RUNBOOK antes de integrar B8/A6.
Regresión ampliada: trece suites host y dieciséis variantes QEMU. La aceptación de B7
y sus dependencias se registra en PR/Project; J3 sigue pendiente de reproducción humana.

## Continuar A6 (2026-12-09)

Rama `feature/vfs-ramfs` (PR #49) actualizada sobre `main` (con D2/D3, B7 y B8 integrados).
Implementa el perfil mínimo ADR-016: ocho archivos de 256 bytes en raíz, sin persistencia,
directorios anidados ni handles. VFS y RAMFS están separados; `syscall` adapta números 6..9
conservando B6 y protege cada operación VFS mediante el mutex público de B7 (`try_lock_mutex`
/ `unlock_mutex`, IF=0 no bloqueante, retornando `Again` ante contención). `FileList` entrega
`DirectoryEntry` de 40 bytes (nombre[32] y tamaño uint64_t), retorna 1/0/error. Los buffers
se validan/copían antes de adquirir el mutex o mutar archivos; `write` reemplaza el contenido.

Core conecta asignaciones de una página por archivo y libera el volumen al terminar la
variante `shell`, verificando baseline físico y métricas de sincronización. Regresión: quince
suites host y diecisiete recorridos QEMU. Leer `A6_RUNBOOK.md` para límites y validación.

## Continuar B9 (2026-12-09)

A6 ya está integrada en `main` (PR #49). `feature/scheduler-comparison` (PR #40) incorpora
`main`, separa la preempción por política mediante `SchedulerPolicy::preempts_on_quantum` y
`active_policy_preempts()` (FCFS no preempta en `on_irq_return`), añade `set_random_seed()` y
`reset_metrics()`, y conecta el benchmark QEMU real `kernel_compare` (FCFS, Round Robin y
Lottery sobre ráfagas `{10, 3, 3}` ticks). Regresión ampliada: dieciséis suites host y
dieciocho recorridos QEMU. Ver `docs/experiments/B9_SCHEDULER_COMPARISON.md`.
