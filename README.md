# MiniOS

**Del bootloader UEFI a la consola de usuario: un sistema operativo educativo para x86-64,
escrito en C++, C y ensamblador.**

Proyecto final de Sistemas Operativos · Escuela Profesional de Ciencia de la Computación ·
Universidad Nacional de San Agustín de Arequipa · Semestre 2026-B

Docente: MSc. Norman Patrick Harvey Arce

[![CI de MiniOS](https://github.com/sandra-aliaga/so-minios/actions/workflows/ci.yml/badge.svg)](https://github.com/sandra-aliaga/so-minios/actions/workflows/ci.yml)
![x86-64](https://img.shields.io/badge/arquitectura-x86--64-blue)
![C++17](https://img.shields.io/badge/kernel-C%2B%2B17%20freestanding-informational)
![UEFI](https://img.shields.io/badge/arranque-UEFI%20propio-success)
![QEMU](https://img.shields.io/badge/ejecución-QEMU-orange)

```text
  ░░▒░░█░                  ██▀██▀██ ▀██▀ ███▄██ ▀██▀ ██▀██ ██▀██
  ░░▒░█                    ██ ██ ██  ██  ██ ▀██  ██  ██ ██ ██▄▄▄
  ░░░█                     █▓░█▓░█▓  █▓░ █▓░ █▓  █▓░ █▓░█▓ ▄▄ █▓
  ░░█░░░░███████           ▀▀    ▀▀ ▀▀▀▀ ▀▀  ▀▀ ▀▀▀▀ ▀▀▀▀▀ ▀▀▀▀▀
  ░██░░░██▓▓███▓██▒        -------------------------------------
  ██░░░█▓▓▓▓▓▓▓█▓████      OS: MiniOS x86-64
  ██░░██▓▓▓(◐)▓█▓█▓█       Kernel: freestanding ELF64
  ███▓▓▓█▓▓▓▓▓█▓█▓▓▓▓█     Loader: MiniOS UEFI loader
  ▀██▓▓█░██▓▓▓▓██▓▓▓▓▓█    Modo: Arranque estándar
  ░▀██▀░░█▓▓▓▓▓▓▓▓▓▓▓▓▓█   Memoria: 141/63859 páginas (248 MiB libres)
  ░░░░▒░░░█▓▓▓▓▓█▓▓▓▓▓▓█   Paginación: 4 KiB · pila con guarda
  ░░░░▒░░░█▓▓▓▓█▓█▓▓▓▓▓█   Sistema: GDT · IDT · TSS · PIC · PIT 100 Hz
  ░▒░░▒░░░█▓▓▓█▓▓▓█▓▓▓▓█
  ░▒░░▒░░░█▓▓▓█░░░█▓▓▓█
  ░▒░░▒░░██▓██░░░██▓▓██
```

<sub>Banner real que MiniOS imprime al arrancar en QEMU.</sub>

## Integrantes

| Integrante | Área principal |
| --- | --- |
| [Sandra Gabriela Aliaga Chaiña](https://github.com/sandra-aliaga) | Plataforma del kernel, modo usuario, shell y VFS |
| [Karla Miluska Bedregal Coaguila](https://github.com/KarlaBedregal) | Memoria, procesos, planificación, sincronización e interbloqueos |
| [Jhonatan Benjamin Mamani Céspedes](https://github.com/JBenjamin01) | Bootloader: lectura y carga del ELF |
| [Jack Franco Llaique Chullunquia](https://github.com/ISacck144) | Bootloader: mapa de memoria, tablas y entrega del control |

El reparto completo de responsabilidades está en [docs/TEAM.md](docs/TEAM.md).

## ¿Qué es MiniOS?

MiniOS es un sistema operativo pequeño, pensado para **entender** cómo funciona un sistema
operativo por dentro. Arranca con un bootloader UEFI escrito por el equipo, carga un kernel
propio en direcciones virtuales altas y ejecuta programas en modo usuario que piden servicios
al kernel mediante llamadas al sistema. Todo se ejecuta en **QEMU**, sobre Linux o Windows
con WSL2.

Cada mecanismo se puede **ver funcionando**: el sistema trae 15 modos de demostración, y
cada uno arranca una máquina virtual que muestra un concepto concreto (paginación,
planificación, mutex, interbloqueos, modo usuario...) con datos reales de la ejecución.

### Lo más destacado

- **Bootloader UEFI propio:** carga el kernel ELF64, rechaza segmentos que sean a la vez
  escribibles y ejecutables (W^X) y entrega un contrato `BootInfo` fijo de 128 bytes. El
  mismo kernel arranca también con Limine.
- **Memoria propia tras el arranque:** el kernel construye su asignador físico, sus tablas de
  páginas de 4 niveles y una pila con página de guarda, y recupera unos 45 MiB que usaba el
  loader.
- **Tres planificadores comparables:** FCFS, Round Robin y Lottery se ejecutan sobre la misma
  carga gracias a la separación entre política y mecanismo.
- **Concurrencia observable:** mutex bloqueante con cola FIFO, detector de ciclos de
  interbloqueo y un monitor que toma instantáneas de la ejecución.
- **Espacio de usuario real:** la shell corre en CPL 3 y usa 10 llamadas al sistema
  (`int 0x80`), que también dan acceso al sistema de archivos.
- **Calidad verificable:** 17 suites de pruebas en el anfitrión, 15 modos en QEMU con el
  bootloader propio (18 con Limine) e integración continua en cada pull request.

## Inspiración: xv6 del MIT

MiniOS sigue la filosofía educativa de **[xv6](https://pdos.csail.mit.edu/6.1810/)**, el
sistema operativo que el grupo PDOS del MIT usa para enseñar en su curso de sistemas
operativos (6.1810, antes 6.828 y 6.S081). xv6 es una reimplementación moderna de la
Unix Version 6 de Dennis Ritchie y Ken Thompson, escrita en C para RISC-V
([código fuente](https://github.com/mit-pdos/xv6-riscv)).

De xv6 tomamos **las ideas, no el código**:

- Subsistemas pequeños que se pueden leer y explicar en una defensa oral.
- Una frontera clara entre kernel y usuario, cruzada solo por llamadas al sistema.
- Preferir un diseño sencillo y correcto antes que uno completo y opaco.

MiniOS es una **implementación independiente**, no un fork: está prohibido copiar código
fuente de xv6. Las diferencias principales:

| | xv6 (MIT) | MiniOS |
| --- | --- | --- |
| Arquitectura | RISC-V, multiprocesador | x86-64, una CPU |
| Lenguaje | C | C++17 freestanding y ensamblador; loader en C |
| Arranque | QEMU carga el kernel directamente | Bootloader UEFI propio y contrato `BootInfo` |
| Planificación | Round Robin | Round Robin, FCFS y Lottery, con comparación medida |
| Sincronización | Spinlocks y sleeplocks | Mutex bloqueante con cola FIFO |
| Interbloqueos | — | Detector de ciclos en el grafo de espera |
| Sistema de archivos | En disco, con registro (log) | VFS con RAMFS en memoria |
| Procesos | `fork`, `exec`, pipes | Procesos e hilos de usuario creados por el kernel; sin pipes |

## Qué incluye

Los nueve requisitos del curso, cada uno con un modo para verlo funcionar:

| Requisito | Qué implementa MiniOS | Modo |
| --- | --- | --- |
| **Kernel y arranque** | Loader UEFI propio que carga un ELF64, contrato `BootInfo` validado por el kernel | `normal` |
| **Shell** | Consola en modo usuario (CPL 3) con comandos propios sobre llamadas al sistema | `shell` |
| **Procesos y PCB** | PCB, estados, recursos e hilos; el fallo de un hilo no tumba a los demás | `threads`, `observe` |
| **Planificación de CPU** | Round Robin, FCFS y Lottery sobre la misma carga, con métricas reales | `compare` |
| **Hilos y sincronización** | Mutex bloqueante FIFO con contención real y contador sin pérdidas | `sync` |
| **Memoria y paginación** | Asignador físico propio, tablas de páginas propias, permisos por página y pila con guarda | `normal`, `user_mode` |
| **Entrada y salida** | Consola por puerto serie COM1 y temporizador PIT a 100 Hz | `shell`, `normal` |
| **Sistema de archivos** | VFS con RAMFS: crear, escribir, leer y listar archivos | `shell` |
| **Interbloqueos** | Detección de ciclos en el grafo de espera de recursos | `deadlock` |

Así se ve, por ejemplo, el resultado del modo `compare`:

```text
  Política      Preempciones   Respuesta total   Turnaround total   Orden de fin
  -----------   ------------   ---------------   ----------------   ------------
  FCFS                   0                26                 42 *   T0 T1 T2
  Round Robin            6                 9 *               49     T1 T2 T0
  Lottery                6                25                 58     T1 T2 T0

  OK FCFS no expulsa: T1 y T2 esperan a que termine T0 (efecto convoy)
  OK Round Robin reparte la CPU por quantum: responde antes y las tareas cortas terminan antes que la larga
```

## Cómo probarlo

### 1. Preparar el entorno

En Ubuntu (nativo o dentro de WSL2), lo mínimo para compilar y ejecutar es:

```sh
sudo apt install git build-essential cmake python3 clang lld qemu-system-x86 ovmf
```

`clang` y `lld` compilan el bootloader UEFI; `qemu-system-x86` y `ovmf` ejecutan la máquina
virtual con firmware UEFI. Para Arch Linux, Windows y las herramientas de formato y análisis,
consulta la [guía de instalación](docs/SETUP.md).

### 2. Abrir el menú de demostraciones

Desde la raíz del repositorio:

```sh
bash scripts/menu-minios.sh
```

El menú compila el bootloader y el kernel del modo elegido, y lo arranca en QEMU.
Pulsa **Ctrl+C** para volver al menú.

| # | Modo | Qué muestra |
| --- | --- | --- |
| 1 | `normal` | Arranque completo, banner y temporizador PIT |
| 2 | `shell` | Consola interactiva `minios>` |
| 3 | `compare` | FCFS, Round Robin y Lottery sobre la misma carga |
| 4 | `sync` | Tres tareas compitiendo por un mutex |
| 5 | `deadlock` | Dos tareas en interbloqueo y el ciclo detectado |
| 6 | `observe` | Estados de las tareas a lo largo de 8 instantáneas |
| 7 | `threads` | Hilos de usuario: memoria compartida, aislamiento y fallo local |
| 8 | `syscalls` | Llamadas al sistema desde modo usuario (pide pulsar una tecla) |
| 9 | `user_mode` | Siete accesos prohibidos bloqueados sin tumbar al kernel |
| 10 | `context` | Cambio de contexto entre dos tareas |
| 11 | `cooperative` | Planificación cooperativa: ceder, bloquear y despertar |
| 12 | `preemptive` | Preempción por temporizador de una tarea que no cede |
| 13 | `protection` | Fallo de protección general provocado a propósito |
| 14 | `nmi` | Interrupción no enmascarable provocada a propósito |
| 15 | `page_fault` | Fallo de página provocado a propósito |

Los modos 13 a 15 terminan **a propósito** con un diagnóstico: comprueban que el kernel
detecta sus propios fallos y se detiene en lugar de seguir con la memoria corrupta.

### 3. Usar la shell

En el modo `shell`, escribe `help` en `minios>`:

| Comando | Qué hace |
| --- | --- |
| `help` | Muestra la ayuda |
| `echo [texto]` | Imprime hasta 4 palabras |
| `id` | Muestra el PID y el TID |
| `info` | Resume procesos, hilos y llamadas al sistema |
| `mem` | Muestra el uso de memoria física |
| `sched` | Muestra los hilos y los ticks del temporizador |
| `ls` | Lista los archivos y sus tamaños |
| `touch /nombre` | Crea un archivo |
| `write /nombre [texto]` | Reemplaza el contenido del archivo |
| `cat /nombre` | Lee el contenido del archivo |
| `exit [código]` | Termina la shell |

```text
minios> touch /nota
OK
minios> write /nota hola mundo
OK
minios> cat /nota
hola mundo
```

RAMFS guarda los archivos en memoria, así que el sistema empieza vacío en cada arranque.

### 4. Pruebas automáticas

| Comando | Qué hace |
| --- | --- |
| `make check` | Compila los contratos y ejecuta las 17 suites de pruebas del anfitrión |
| `make smoke` | Arranca los 15 modos en QEMU con el bootloader propio y verifica su salida |
| `make smoke-limine` | Repite los recorridos con Limine (18 modos, incluidos los contratos inválidos) |
| `make test` | `make check`, la validación del ELF del kernel y `make smoke` |
| `make run` / `make run-shell` | Arranca directamente el modo `normal` o `shell` |

La [integración continua](docs/CI.md) repite estas pruebas en cada pull request. Los
registros de cada modo quedan en `build/smoke/custom/<modo>/serial.log`.

## Cómo arranca MiniOS

```mermaid
flowchart LR
    Firmware["Firmware UEFI"] --> Loader["Bootloader propio"]
    ELF["Kernel en formato ELF64"] -->|Carga segmentos| Loader
    Loader -->|Entrega BootInfo y transfiere el control| Kernel["Entrada del kernel"]
    Kernel --> Runtime["Memoria, interrupciones y ejecución"]
```

1. **Carga del kernel.** El firmware ejecuta el [bootloader UEFI](boot/custom/README.md),
   escrito en C. El [cargador ELF](boot/custom/src/elf_image.c) lee `boot/kernel.elf`,
   valida su formato y copia cada segmento a memoria física.
2. **Entrega del control.** El [módulo de transferencia](boot/custom/src/transfer.c) recoge
   el mapa de memoria, prepara las tablas de páginas y construye
   [`BootInfo`](docs/boot/bootloader_kernel_contract.md). Después sale de los servicios de
   UEFI y salta al kernel.
3. **Arranque del kernel.** El kernel desconfía del loader: valida `BootInfo` y el mapa de
   memoria, instala sus tablas de CPU (GDT, IDT, TSS), construye sus propias tablas de
   páginas y recupera la memoria que usó el loader.

Gracias al contrato `BootInfo`, el mismo kernel también arranca con Limine, que se conserva
como ruta alternativa.

## Arquitectura

El kernel es **monolítico y modular**: sus subsistemas comparten el espacio privilegiado,
pero se comunican solo mediante APIs públicas acotadas. La shell se ejecuta en modo usuario
y pide servicios al kernel con `int 0x80`.

```mermaid
flowchart TB
    Shell["Modo usuario · shell en C++"] -->|"Llamadas al sistema · int 0x80"| Syscall
    subgraph Kernel["Modo kernel · C++ y ensamblador"]
        Syscall["Despacho de llamadas"]
        Syscall --> IO["Consola serie y archivos · VFS / RAMFS"]
        Syscall --> Tasks["Procesos, hilos y planificación"]
        Tasks --> Memory["Memoria física y virtual"]
        Tasks --> CPU["x86-64 · interrupciones y cambio de contexto"]
        Sync["Mutex y detección de interbloqueos"] --> Tasks
        Monitor["Monitor de tareas y memoria"] -.-> Tasks
        Monitor -.-> Memory
    end
```

El planificador separa el **mecanismo** (cambiar de tarea) de la **política** (elegir cuál):
por eso Round Robin, FCFS y Lottery se intercambian sin tocar el cambio de contexto
([ADR-003](docs/decisions/ADR-003-policy-mechanism-separation.md)).

## Estructura del repositorio

```text
boot/custom/   Bootloader UEFI propio (C)
kernel/        Kernel: arquitectura x86-64, memoria, procesos, planificador,
               sincronización, interbloqueos, llamadas al sistema, VFS y monitor
user/          Shell y programas de usuario (CPL 3)
shared/        Contrato BootInfo compartido entre loader y kernel
benchmarks/    Demos de planificación, sincronización e interbloqueos
tests/         Pruebas del anfitrión y de integración
scripts/       Menú de demos, ejecución en QEMU y comprobaciones
docs/          Arquitectura, decisiones (ADR), runbooks y experimentos
entregables/   Plantilla LaTeX común para los documentos de entrega
```

## Documentación

- [Arquitectura](docs/architecture/overview.md) y [diagramas de comportamiento](docs/architecture/diagrams.md)
- [Decisiones de diseño (ADR)](docs/decisions/README.md)
- [Contrato de arranque](docs/boot/bootloader_kernel_contract.md)
- Experimentos: [comparación de planificadores](docs/experiments/B9_SCHEDULER_COMPARISON.md) y [detección de interbloqueos](docs/experiments/B8_DEADLOCK.md)
- [Requisitos del curso](docs/COURSE_REQUIREMENTS.md)
- [Guía de contribución](CONTRIBUTING.md)

## Alcance y límites

MiniOS cubre los requisitos del curso con un alcance deliberadamente acotado:

- Una sola CPU, probado en QEMU (q35, 256 MiB, firmware OVMF).
- Sistema de archivos volátil: RAMFS guarda hasta 8 archivos de 256 bytes en el directorio
  raíz, sin subdirectorios ni disco.
- La shell es una imagen fija de hasta 4 KiB embebida en el kernel: no hay cargador de
  programas ni `fork`/`exec`.
- El detector informa el ciclo de interbloqueo, pero no lo resuelve: para repetir la prueba
  se arranca otra máquina virtual.
- Sin heap dinámico en el kernel: usa tablas estáticas y el asignador de páginas.
- Sin IPC entre procesos (pipes o colas de mensajes) ni reemplazo de páginas: quedaron como
  ampliaciones posibles.
- Cada demostración es una variante del kernel que se arranca por separado, para que cada
  experimento sea aislado y reproducible.
