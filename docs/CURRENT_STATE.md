# Estado actual

## Fase actual

A1, A2 y B1/J1 integrados mediante PR #22/#23/#24. La corrección de enlace de símbolos se integró en PR #28. El kernel tiene asignador físico, tablas/pila propias y recuperación de memoria del loader. B2/B3 están integrados mediante PR #25/#26 en la base `61d04e9`: lógica de procesos y Round Robin con pruebas host. Sus fuentes aún no forman parte del ELF del kernel ni ejecutan tareas reales. C0 sigue abierto y tiene [ADR-008 aceptado](decisions/ADR-008-runtime-interfaces.md), con D1–D6 aprobados para contextos, estados y coordinación con IRQ. Consultar [J1_RUNBOOK.md](boot/J1_RUNBOOK.md).

## Qué compila

`make check` compila todas las cabeceras públicas y ejecuta seis suites host (validador, asignador físico, paginación, procesos, Round Robin y preparación de contextos); `make kernel` produce ELF64 ET_EXEC original desde 0xffffffff80000000 y verifica su layout. GCC 16.2.1, C++17 freestanding, sin libc/libstdc++ enlazadas, excepciones, RTTI, red zone, PIE ni SIMD. Reproducido también en Ubuntu 26.04 (WSL2) con g++-16 y g++-15. Las declaraciones `extern "C"` de símbolos de `linker.ld` o del Assembly deben quedar fuera de namespaces anónimos: dentro, GCC las mangla y el ELF no enlaza; el resultado depende de la versión del compilador (GCC PR c++/70476). clang-tidy analiza C/C++ y sus variantes; Assembly se verifica al ensamblar y ejecutar.

Los targets del kernel fijan `-march=x86-64 -mtune=generic` para no heredar instrucciones
como BMI2 del compilador host que `qemu64` no soporta. El límite SIMD por sí solo no fija
la ISA. Consultar ADR-005 y [CI.md](CI.md) para el diagnóstico observado en Ubuntu 26.04.

## Qué se ejecuta

`make run` muestra salida COM1 real en QEMU q35/TCG, una CPU, 256 MiB y OVMF. `make smoke` prueba ocho recorridos: contextos cooperativos, normal, magic inválido, mapa sin reserva, UD2, protección general, vector NMI por software y fallo de página. El caso normal comprueba memoria propia y diez ticks PIT; no demuestra tareas ni preempción. `make image` prepara carpeta EFI, no ISO. `make debug` configura QEMU pausado para GDB; no se afirma una sesión interactiva GDB probada.

## Subsistemas implementados

Entrada/adaptador Limine, diagnóstico IDT fatal mínimo, COM1, logger con sink reemplazable, pánico/invariantes, validador puro y runtime mínimo memcpy/memset. A2 añade GDT/TSS/IST propias, IRQ PIC y timer PIT. La entrada conserva inicialmente tablas y pila del loader; J1 las abandona antes de recuperar su memoria. B1/J1 añaden asignador físico y paginación propia. B2/B3 implementan lógica de procesos y selección RR probada en host; A3 ejecuta contextos cooperativos en una demo aislada. La conexión de procesos/RR al kernel, preempción y shell siguen pendientes.

## Subsistemas con declaraciones iniciales

Layout compartido BootInfo; identificadores, estados y métricas de procesos; políticas, control y métricas del planificador; métricas de memoria, sincronización y llamadas; pánico, invariantes y registro. Las APIs de procesos y selección RR ya tienen implementaciones integradas para pruebas host; no deben confundirse con tareas ejecutadas en el kernel. ADR-008 acepta el contrato cooperativo; A3 lo implementa en arquitectura y lo consume desde una demo privada de core. La integración con procesos e IRQ pertenece a J2. Memoria y arranque sí tienen las implementaciones descritas arriba. Una declaración no es un servicio del kernel utilizable.

## Problemas conocidos

- Git y el hook ejecutable están inicializados; el usuario instaló el hook localmente. Esta sesión monta `.git` en solo lectura, así que las reinstalaciones requieren una terminal con escritura. Ambos hooks pasaron sobre archivos explícitos. La base ya está registrada en Git; `prek run --all-files` comprueba los archivos versionados. Las guías nuevas deben incluirse en el siguiente commit.
- El contrato v1 se probó mediante Limine; el loader UEFI propio y pruebas entre ambas rutas siguen pendientes. El consumidor actual limita a 512 regiones y deja los opcionales sin publicar.
- La carpeta FAT/QEMU es un artefacto de desarrollo; el empaquetado portable sigue pendiente. La reproducción en Windows mediante WSL2 ya se verificó: los siete recorridos QEMU pasan con OVMF de Ubuntu 26.04.
- Sincronización, coherencia de instantáneas, eventos de procesos y ABI de usuario siguen abiertos; no pueden validarse mediante declaraciones.

## Ramas y áreas de trabajo

A1/A2, B1/J1 y B2/B3 están integrados en `main`. La rama `docs/runtime-interfaces` publica el contrato C0 sobre `61d04e9`. La rama `feature/context-switch`, basada en C0, implementa A3 sin integrar todavía en `main`; D1–D6 de ADR-008 ya fueron aprobados por el usuario. Los roles del OS son A = sandra-aliaga y B = KarlaBedregal; los roles del bootloader siguen pendientes de vincular a cuentas. Ser responsable no da exclusividad de edición; acordar archivos antes de trabajar.

## Próximas tareas recomendadas

1. Leer el contrato v1 y ADR-004 en ambos equipos; coordinar archivos y tareas.
2. Revisar e integrar el contrato C0 de ADR-008, con D1–D6 aprobados, y revisar la demo cooperativa A3.
3. Integrar A3 tras C0 y continuar J2, conectando procesos y selección antes de preempción. El equipo del loader debe validar el mismo ELF mediante su ruta propia.
4. Verificar la protección y los checks obligatorios de `main` según [CI.md](CI.md). Las PRs #25/#26 pasaron ambos jobs antes de integrarse; ese resultado no demuestra ejecución de tareas.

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

El workflow de [CI.md](CI.md) comprueba formato, contratos, suites host, ELF, análisis y ocho recorridos QEMU en compilaciones limpias con GCC 13/14. Análisis usa Ubuntu 24.04; arranque usa Ubuntu 26.04 con QEMU reciente. El perfil requiere QEMU 9.0 o posterior por la corrección de IRQ PIC con APIC globalmente desactivado. Se reprodujo el bloqueo de QEMU 8.2 y el éxito con QEMU 11.1 usando el mismo ELF de GCC 14 y firmware. Los resultados remotos deben consultarse en los checks del commit publicado. CI conserva ELF y logs como artefactos; la protección de `main` requiere configurar ambos checks como obligatorios en GitHub.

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
