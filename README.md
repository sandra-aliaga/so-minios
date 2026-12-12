# MiniOS

**Proyecto final de Sistemas Operativos · Universidad Nacional de San Agustín de Arequipa · 2026**

## Integrantes

- [Sandra Aliaga](https://github.com/sandra-aliaga)
- [Karla Miluska Bedregal Coaguila](https://github.com/KarlaBedregal)
- [Jack Franco Llaique Chullunquia](https://github.com/ISacck144)
- [Jhonatan Benjamin Mamani Céspedes](https://github.com/JBenjamin01)

MiniOS es un sistema operativo educativo para **x86-64**. El proyecto incluye un cargador
de arranque UEFI propio, un kernel con módulos de memoria y planificación, y una consola
de usuario desde la que se pueden consultar recursos y trabajar con archivos en RAM.
Se ejecuta en **QEMU**.

## Cómo arranca MiniOS

```mermaid
flowchart LR
    Firmware["Firmware UEFI"] --> Loader["Bootloader propio"]
    ELF["Kernel en formato ELF64"] -->|Carga segmentos| Loader
    Loader -->|Entrega BootInfo y transfiere el control| Kernel["Entrada del kernel"]
    Kernel --> Runtime["Memoria, interrupciones y ejecución"]
```

### 1. Carga del kernel

El firmware ejecuta nuestro [bootloader UEFI](boot/custom/README.md), escrito en C.
El [cargador ELF](boot/custom/src/elf_image.c) lee `boot/kernel.elf`, valida su formato
ELF64 y coloca los segmentos del kernel en memoria.

### 2. Entrega del control

El [módulo de transferencia](boot/custom/src/transfer.c) recoge el mapa de memoria,
prepara las tablas de páginas y construye [`BootInfo`](docs/boot/bootloader_kernel_contract.md).
Después sale de los servicios de arranque de UEFI y salta a la entrada del kernel.
En el modo `normal`, la consola muestra `MINIOS_LOADER_HANDOFF` y luego `MINIOS_BOOT_OK`.

## Cómo se divide el sistema

El kernel es **monolítico y modular**. Sus subsistemas se ejecutan en el mismo espacio
privilegiado y tienen responsabilidades separadas. La shell, escrita en C++, se ejecuta
en modo usuario y solicita servicios al kernel mediante llamadas al sistema.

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

### 3. Procesos, hilos y planificación

El [gestor de procesos](kernel/process/) mantiene los estados y recursos, y el
[planificador](kernel/scheduler/) decide qué hilo se ejecuta. El modo `compare` usa la
misma carga para comparar **Round Robin, FCFS y Lottery**. En `deadlock`, dos tareas retienen
un mutex cada una y esperan el de la otra. El [detector](kernel/deadlock/) muestra ese ciclo.

### 4. Shell y archivos

La [shell](user/shell/) usa llamadas al sistema para consultar recursos y operar sobre el
[sistema de archivos](kernel/fs/). En el modo `shell` se puede crear, escribir, leer y listar
archivos. **RAMFS** guarda los datos en memoria y empieza vacío en cada arranque.

## Cómo probarlo

Instala el [entorno de trabajo](docs/SETUP.md) y ejecuta desde la raíz del repositorio:

```sh
bash scripts/menu-minios.sh
```

El menú explica qué observar en cada uno de los **15 modos**, prepara el bootloader y
compila en `build/` la variante elegida. Cada opción abre su propia VM. Pulsa **Ctrl+C**
para volver al menú.

| Opción | Qué observar |
| --- | --- |
| **1 · Arranque básico** | El kernel valida el arranque e inicia el temporizador. |
| **3 · Comparación de políticas** | Contrasta los tiempos de respuesta y las preempciones entre los tres planificadores. |
| **5 · Detección de un interbloqueo** | Dos tareas quedan bloqueadas al esperar el mutex que posee la otra. El detector muestra el ciclo. |
| **2 · Consola interactiva** | Escribe `help` en `minios>`. Prueba `ls`, `touch /nota`, `write /nota hola mundo` y `cat /nota`. |

Para repetir las comprobaciones automáticamente, usa `make smoke` para los 15 casos de
QEMU con el bootloader propio, o `make test` para incluir también las pruebas del anfitrión
y la validación del ELF. Los registros se guardan en `build/smoke/custom/<modo>/serial.log`.

Código y documentación para ampliar la revisión: [bootloader](boot/custom/),
[kernel](kernel/), [programas de usuario](user/), [arquitectura](docs/architecture/overview.md)
y [pruebas e integración continua](docs/CI.md).
