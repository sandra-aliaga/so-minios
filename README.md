# MiniOS

MiniOS es un proyecto universitario de sistemas operativos para **x86-64**, desarrollado en **C++ y Assembly**, con **QEMU** como entorno principal de ejecución. Busca que los mecanismos de un sistema operativo sean comprensibles, observables y aptos para experimentos reproducibles.

Su filosofía educativa sigue a xv6: subsistemas pequeños, fronteras explícitas entre kernel y usuario, y código que los estudiantes puedan explicar en una defensa oral. MiniOS es una implementación independiente, no un fork de xv6; **está prohibido copiar código fuente de xv6**.

## Estado actual

**Base actual: arranque, memoria propia y tareas de kernel con Round Robin.** A1/A2 y B1/J1 aportan ELF/Limine, BootInfo, COM1, GDT/IDT/TSS, PIT y memoria propia. B2/B3 y A3 están integrados; J2 conecta estados, contextos y selección RR en dos variantes de prueba: cooperación con bloqueo/despertar e idle, y preempción de una tarea sin `yield`. Son tareas de kernel en una CPU, con pilas estáticas y espacio de direcciones compartido. A4 añade una demo CPL 3 con llamadas `int 0x80` y fallos de usuario recuperados; B5 añade PCB y threads CPL 3 con memoria compartida y pilas propias en una variante nueva. B6 integra seis servicios mínimos por int 0x80; A5 integra una shell C++ CPL 3 en PR #37. A6 implementa un perfil VFS/RAMFS para revisión, con aceptación B7 pendiente; consultar [A6_RUNBOOK.md](docs/kernel/A6_RUNBOOK.md). D0–D3 integran el bootloader UEFI propio, que carga el ELF y transfiere el control al kernel. Consultar [A5_RUNBOOK.md](docs/kernel/A5_RUNBOOK.md). Consultar [B6_RUNBOOK.md](docs/kernel/B6_RUNBOOK.md). Consultar [B5_RUNBOOK.md](docs/kernel/B5_RUNBOOK.md). Consultar [A4_RUNBOOK.md](docs/kernel/A4_RUNBOOK.md), [J2_RUNBOOK.md](docs/boot/J2_RUNBOOK.md), [A3_RUNBOOK.md](docs/boot/A3_RUNBOOK.md), [J1_RUNBOOK.md](docs/boot/J1_RUNBOOK.md) y [CURRENT_STATE.md](docs/CURRENT_STATE.md).

## Arquitectura

El kernel es monolítico modular: los subsistemas compartirán el espacio de direcciones del kernel, pero se comunicarán mediante APIs públicas acotadas. Esto mantiene una implementación accesible, con responsabilidades claras y sin ocultar los conceptos del sistema operativo detrás de un framework.

```text
Limine -> adaptador --+                     Futura shell / demos de usuario
                     |                                  |
UEFI propio ---------+-> BootInfo -> kernel      llamadas al sistema
                                  |                     |
                         arquitectura / controladores  monitor
                                  |                     |
                        memoria / procesos / sincronización / planificador
                                  |
                              IPC / VFS
```

El diagrama muestra relaciones durante la ejecución. Las [reglas de dependencias](docs/architecture/dependencies.md) definen qué dependencias de código están permitidas.

El kernel consume un contrato compartido `BootInfo`, no las estructuras de un loader concreto. Limine puede usarse como ruta temporal de desarrollo o respaldo; dos integrantes pueden desarrollar la ruta UEFI propia en paralelo. Ambas deben cumplir el mismo [contrato de arranque](docs/boot/bootloader_kernel_contract.md). El [perfil académico aceptado](docs/decisions/ADR-004-academic-boot-profile.md) fija UEFI/QEMU con una CPU, ELF64 estático en direcciones virtuales altas, HHDM y páginas de 4 KiB como base. BootInfo v1 ocupa 128 bytes y registra offset HHDM y reserva física de la imagen. El kernel construirá su asignador y tablas propios; el diagnóstico inicial será por COM1.

Las áreas principales del kernel son:

| Área | Responsabilidad |
|---|---|
| `arch/x86_64` | Operaciones de CPU, interrupciones, paginación de bajo nivel y cambio de contexto |
| `core`, `debug` | Entrada e inicialización, pánico e invariantes, interfaz de registro |
| `memory` | Asignación física, memoria virtual, heap y experimentos de reemplazo |
| `process`, `scheduler` | Estado y estadísticas de procesos; mecanismo de despacho y políticas |
| `sync`, `ipc` | Primitivas de sincronización y comunicación entre procesos |
| `syscall` | Frontera de usuario, validación, despacho, trazas y estadísticas |
| `fs`, `drivers` | VFS/RAMFS; terminal, teclado y temporizador |
| `deadlock`, `monitor` | Relaciones entre recursos; observación educativa y controles |

El planificador separa el mecanismo de las políticas. Round Robin ya tiene selección lógica; FCFS y Lottery siguen previstos. El reemplazo de páginas podrá comparar FIFO y CLOCK en una etapa posterior. B4 añade instantáneas coherentes de solo lectura y una demo de estados/páginas; el monitor solicitará futuros cambios mediante APIs de control separadas; nunca modificará colas o tablas privadas. La shell pertenecerá al espacio de usuario y accederá al kernel mediante llamadas al sistema.

## Organización del repositorio

```text
boot/          Rutas de UEFI propio e integración con Limine
shared/        Contratos compartidos de arranque
kernel/        Arquitectura y fronteras públicas/privadas de subsistemas
user/          Futura shell y demostraciones educativas
tests/         Comprobaciones de contratos y futuras pruebas de integración
benchmarks/    Futuras cargas reproducibles y resultados
docs/          Arquitectura, arranque, ADRs, equipo y notas de traspaso
scripts/       Formato, comprobaciones y scripts pendientes de QEMU e imágenes
third_party/   Futuras dependencias externas documentadas
```

El [árbol completo del repositorio](docs/REPOSITORY_TREE.md) incluye los archivos fuente y los marcadores de directorios vacíos.

## Instalación del entorno

Cada integrante prepara sus herramientas siguiendo [docs/SETUP.md](docs/SETUP.md): Ubuntu, Arch Linux o Windows mediante WSL2, instalación de herramientas, activación de hooks y primera comprobación del clon. La guía distingue las comprobaciones actuales de las dependencias de arranque pendientes.

## Probar MiniOS con el wizard

Con el [entorno instalado](docs/SETUP.md), ejecuta esto desde la raíz del repositorio:

```sh
bash scripts/menu-minios.sh
```

El wizard es el punto de entrada para recorrer los **15 modos de MiniOS**. Al elegir uno,
explica qué prueba realiza y qué salida o entrada debes esperar. Prepara el bootloader UEFI
propio, compila la variante seleccionada en **`build/`** y la arranca en QEMU. La primera
compilación de un modo puede tardar más. Si falla, el menú muestra el detalle y deja el
registro en `build/menu-build.log`.

1. Elige **1 · Arranque básico** para comprobar la carga del kernel y el temporizador.
2. Pulsa **Ctrl+C** para cerrar QEMU y volver al wizard. Elige **2 · Consola interactiva** y
   escribe `help` en `minios>` para explorar los comandos del sistema.
3. Vuelve al menú y elige el escenario que quieras probar. Cada selección inicia una VM
   independiente. Elige **0** para salir del wizard.

## Pruebas automáticas

El wizard permite probar los modos manualmente. Para ejecutar las comprobaciones de forma
automática desde la terminal del equipo:

```sh
make smoke   # Ejecuta los 15 casos en QEMU con el bootloader propio
make test    # Añade las pruebas del anfitrión y la validación del ELF
```

Los logs de consola de `make smoke` y `make test` quedan en
`build/smoke/custom/<modo>/serial.log`. Para desarrollo, `make check` ejecuta las pruebas
del anfitrión, `make format-check` comprueba el formato, `make format` aplica el formato
y `make lint` ejecuta el análisis estático. La ruta alternativa de Limine se conserva para
las comprobaciones descritas en la [guía de integración del arranque](docs/boot/D3_RUNBOOK.md).

## Organización del trabajo

La consigna exige nueve áreas funcionales y la entrega vence en la segunda semana de diciembre. El [plan paralelo para los dos integrantes del OS](docs/OS_WORK_PLAN.md) divide plataforma e integración para OS-A y memoria y ejecución para OS-B, con paquetes, puntos de integración, una primera semana y calendario hasta diciembre. La [tabla del equipo](docs/TEAM.md) reparte también el trabajo posterior y del bootloader.

Los [diagramas de comportamiento](docs/architecture/diagrams.md) muestran arranque, estados, planificación, memoria, monitor, PCB/threads, VFS y deadlocks. Se muestran como diagramas Mermaid en GitHub y describen funciones futuras, no implementaciones existentes. Consultar los [requisitos y evidencia de entrega](docs/COURSE_REQUIREMENTS.md).

## Tareas y agentes

Las tareas están en [mini-os-kanban](https://github.com/users/sandra-aliaga/projects/4), como issues de este repositorio. A corresponde a `sandra-aliaga` y B a `KarlaBedregal`. Consultar [el índice](docs/TASKS_INDEX.md) y [el flujo de trabajo con gh](docs/TASK_WORKFLOW.md). El puente breve [CLAUDE.md](CLAUDE.md) remite a las reglas comunes sin duplicarlas.

## Contribución y primeros pasos

Realiza cambios pequeños, centrados en un módulo y revisados por compañeros. Lee [CONTRIBUTING.md](CONTRIBUTING.md), la [lista de revisión](docs/CODE_REVIEW_CHECKLIST.md) y la [asignación de responsabilidades](docs/TEAM.md). Las decisiones de arquitectura están en [docs/decisions](docs/decisions/README.md).

Toda la documentación Markdown, actual y futura, y los mensajes de commit se escriben en español. Los commits siguen el formato `área: acción breve en español`, por ejemplo `scheduler: agrega la interfaz de políticas`; la convención completa está en [CONTRIBUTING.md](CONTRIBUTING.md#mensajes-de-commit). Los identificadores, APIs y rutas permanecen en inglés. Los comentarios, docstrings y documentación de APIs se escriben en español.

Un estudiante o agente nuevo debe leer, en este orden:

1. Este README.
2. [docs/CURRENT_STATE.md](docs/CURRENT_STATE.md).
3. La [visión de arquitectura](docs/architecture/overview.md).
4. Las [reglas de dependencias](docs/architecture/dependencies.md).
5. Los [ADRs](docs/decisions/README.md).
6. [CONTRIBUTING.md](CONTRIBUTING.md).
7. [AGENTS.md](AGENTS.md).
8. El README del módulo correspondiente.

Para trabajar en el bootloader, lee además ambos documentos de [docs/boot](docs/boot). Para el planificador, lee [ADR-003](docs/decisions/ADR-003-policy-mechanism-separation.md). El [documento de traspaso](docs/AGENT_HANDOFF.md) registra qué trabajo puede hacerse en paralelo y qué decisiones están pendientes.

El flujo de [integración continua](docs/CI.md) comprueba las PRs desde una compilación limpia y conserva ELF y logs QEMU para revisión. Su activación remota y los checks obligatorios se verifican en GitHub.
