# Estado actual

## Fase actual

Base de la fase 0 creada el 2026-10-05. Toda la documentación Markdown y los mensajes de commit deben estar en español. El siguiente hito ejecutable es arrancar hasta la entrada del kernel.

## Qué compila

`make check` configura CMake y compila 11 unidades independientes de headers públicos y las comprobaciones de ABI de arranque. Usa GCC/Clang local en x86-64, C++17, modo freestanding, sin excepciones, RTTI ni red zone. No hay kernel enlazado ni toolchain de producción. Estas comprobaciones solo compilan; no verifican el enlace ni la ausencia de dependencias de la biblioteca estándar. `make format-check` y `make lint` comprueban estilo y análisis estático; pasaron en este entorno con GCC 16.2.1.

## Qué se ejecuta

Solo comprobaciones de desarrollo. No se ejecutan OS, loader, programas, shell ni imagen QEMU. `make image`, `make run` y `make debug` fallan expresamente con mensajes de fase 0.

## Subsistemas implementados

Ninguno durante la ejecución. Se completaron directorios, documentos de módulos, arquitectura y ADRs, colaboración y traspaso, contrato académico de arranque aceptado, configuración de formato y análisis, valores de configuración de compilación, scripts de comprobación y hooks versionados.

## Subsistemas con declaraciones iniciales

Layout compartido BootInfo; identificadores, estados y métricas de procesos; políticas, control y métricas del planificador; métricas de memoria, sincronización y llamadas; pánico, invariantes y registro. Todas las funciones carecen de implementación. Las demás APIs están pendientes. Una declaración no es un servicio del kernel utilizable.

## Problemas conocidos

- Git y el hook ejecutable están inicializados; el usuario instaló el hook localmente. Esta sesión monta `.git` en solo lectura, así que las reinstalaciones requieren una terminal con escritura. Ambos hooks pasaron sobre archivos explícitos. La base ya está registrada en Git; `prek run --all-files` comprueba los archivos versionados. Las guías nuevas deben incluirse en el siguiente commit.
- El contrato BootInfo v1 y el perfil de arranque están aceptados, pero no implementados. Las aserciones comprueban 128 bytes y offsets; todavía no hay prueba real de mapeos, carga ni transferencia.
- `linker.ld` y los scripts QEMU e imágenes son elementos pendientes explícitos.
- Sincronización, coherencia de instantáneas, eventos de procesos y ABI de usuario siguen abiertos; no pueden validarse mediante declaraciones.

## Ramas y áreas de trabajo

Git está en `main` con la base inicial registrada (commit observado: `63fb99f`). Los roles del OS son A = sandra-aliaga y B = KarlaBedregal; los roles del bootloader siguen pendientes de vincular a cuentas. Ser responsable no da exclusividad de edición; acordar archivos antes de trabajar.

## Próximas tareas recomendadas

1. Leer el contrato v1 y ADR-004 en ambos equipos; coordinar archivos y tareas.
2. Materializar el layout ELF y las entradas acordadas; fijar toolchain, versiones y adquisición de Limine y OVMF.
3. Implementar la ruta mínima de fase 1 con salida COM1 y una prueba real en QEMU. Validar después el mismo ELF mediante el loader propio.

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
