# Diagramas de comportamiento de MiniOS

Estos diagramas describen el comportamiento esperado, **todavía no implementado**. Las APIs actuales solo contienen declaraciones; los nombres de operaciones en los diagramas son descripciones de responsabilidades, salvo cuando se cita expresamente una API existente. No sustituyen los contratos ni autorizan acceso a estructuras privadas.

GitHub muestra diagramas incluidos en bloques `mermaid` dentro de archivos Markdown. No necesitan plugins del repositorio. Se usa sintaxis básica para facilitar su compatibilidad. Referencia: [diagramas en GitHub](https://docs.github.com/en/get-started/writing-on-github/working-with-advanced-formatting/creating-diagrams).

## 1. Qué pertenece a cada equipo

Las flechas indican una transferencia o una llamada entre componentes; no son dependencias de inclusión de headers. Para esas dependencias, consultar [dependencies.md](dependencies.md).

```mermaid
flowchart TB
    subgraph BOOT["Equipo del bootloader"]
        UEFI["UEFI propio: carga ELF y prepara memoria"]
        LIMINE["Limine: ruta de desarrollo"]
    end
    subgraph A["OS-A: plataforma e integración"]
        ADAPTER["Adaptador Limine"]
        ENTRY["Entrada común y validación de BootInfo"]
        ARCH["CPU, excepciones, timer y cambio de contexto"]
        OUTPUT["Salida serie y diagnóstico"]
    end
    subgraph B["OS-B: memoria y ejecución"]
        MEMORY["Asignación física y memoria virtual genérica"]
        PROCESS["Estado y ciclo de vida de tareas"]
        SCHED["Mecanismo y política Round Robin"]
        METRICS["Instantáneas públicas y demos"]
    end
    UEFI -->|"BootInfo v1"| ENTRY
    LIMINE --> ADAPTER
    ADAPTER -->|"BootInfo v1"| ENTRY
    ENTRY --> ARCH
    ENTRY --> OUTPUT
    ENTRY --> MEMORY
    MEMORY -->|"Páginas para pilas y tablas"| PROCESS
    SCHED -->|"Consulta y transiciones públicas"| PROCESS
    SCHED -->|"Solicitud de cambio de contexto"| ARCH
    METRICS -->|"Solo APIs públicas"| MEMORY
    METRICS -->|"Solo APIs públicas"| PROCESS
    METRICS -->|"Solo APIs públicas"| SCHED
```

`OS-A` y `OS-B` son roles de trabajo para los dos integrantes del OS, no módulos nuevos. Ambos revisan la integración; el contrato compartido se coordina también con los integrantes del bootloader.

## 2. Arranque e inicialización

Las dos rutas convergen antes del kernel genérico. El adaptador pertenece a arquitectura y convierte las respuestas nativas a BootInfo v1. El contrato fija HHDM, una CPU y salto a `_start`; consultar [la transferencia](../boot/bootloader_kernel_contract.md).

```mermaid
flowchart TD
    NATIVE["UEFI propio"] --> HANDOFF["BootInfo v1 y estado de entrada acordado"]
    LIMINE["Limine"] --> ADAPTER["Adaptador: normaliza datos y pila"]
    ADAPTER --> HANDOFF
    HANDOFF --> START["_start: puente Assembly a C++"]
    START --> EARLY["Salida serie y excepciones tempranas"]
    EARLY --> VALIDATE{"¿BootInfo válido?"}
    VALIDATE -->|"No"| FAIL["Diagnóstico y detención controlada"]
    VALIDATE -->|"Sí"| COPY["Conservar o copiar datos necesarios"]
    COPY --> PMM["Asignador: solo páginas completas Usable"]
    PMM --> TABLES["Crear tablas, pila y descriptores propios"]
    TABLES --> REPLACE["Reemplazar el entorno de arranque"]
    REPLACE --> RETAIN{"¿Quedan referencias temporales?"}
    RETAIN -->|"Sí"| KEEP["Mantener sus reservas"]
    RETAIN -->|"No"| RECLAIM["Recuperar BootloaderReclaimable"]
    KEEP --> TIMER["Configurar temporizador e interrupciones"]
    RECLAIM --> TIMER
    TIMER --> TASKS["Crear tareas y activar planificación"]
```

El orden exacto entre copiar y conservar depende de los recursos disponibles. No recuperar memoria solo por cambiar CR3: deben dejar de usarse datos, pila, código, tablas y descriptores del loader. El ejemplo de validación supone manejo temprano de excepciones y un puntero inicial legible, garantizado por el loader.

## 3. Estados de una tarea

Los nombres coinciden con `ProcessState`. Durante el primer hito pueden usarse tareas del kernel para probar cambio de contexto; eso **no demuestra procesos aislados en espacio de usuario**.

```mermaid
stateDiagram-v2
    [*] --> New
    New --> Runnable: Recursos y contexto preparados
    Runnable --> Running: El mecanismo la despacha
    Running --> Runnable: Cede CPU o agota quantum
    Running --> Blocked: Espera un recurso o evento
    Blocked --> Runnable: El recurso o evento está disponible
    Running --> Terminated: Termina
    New --> Terminated: Falla la creación
    Terminated --> [*]: Sin referencias y recursos liberados
```

La figura usa los nombres actuales de ProcessState como vocabulario del primer hito. Al añadir varios threads por PCB, habrá que separar el estado de cada thread del ciclo de vida del proceso; el apartado 7 muestra esa distinción y todavía no fija tipos nuevos.

El gestor de procesos modifica el estado. El planificador solicita transiciones mediante su API, no escribe el PCB directamente. Una tarea bloqueada no aparece en candidatos ejecutables; una tarea en ejecución pertenece a una sola CPU. Cancelación de tareas bloqueadas y relaciones padre/hijo quedan fuera de este primer esquema.

## 4. Planificación y cambio de contexto

El evento puede ser cesión voluntaria o fin de quantum. El timer genera el evento; la política selecciona; arquitectura ejecuta el cambio. Primero se valida la versión cooperativa y después la preemptiva mediante timer.

```mermaid
sequenceDiagram
    participant Event as Evento o temporizador
    participant Scheduler as Mecanismo del planificador
    participant Process as Gestor de procesos
    participant Policy as Política Round Robin
    participant Arch as Arquitectura x86-64
    Event->>Scheduler: Solicitar replanificación
    Note over Scheduler,Process: Zona crítica según el protocolo acordado
    Scheduler->>Process: Guardar transición de la tarea actual
    Scheduler->>Process: Obtener vista de candidatos elegibles
    Process-->>Scheduler: IDs y metadatos inmutables
    Scheduler->>Policy: Seleccionar entre candidatos
    Policy-->>Scheduler: ID elegido o kInvalidProcessId
    alt Existe candidato
        Scheduler->>Process: Marcar el siguiente como Running
        Scheduler->>Arch: Cambiar de contexto
        Note over Scheduler,Arch: La pila cambia; cada contexto continúa donde se suspendió
    else No existe candidato
        Scheduler->>Arch: Ejecutar contexto o ruta idle
    end
```

La zona crítica se define conjuntamente antes de implementar: una CPU puede sufrir carreras entre código de tarea e interrupciones. No mantener bloqueos por accidente al cambiar de pila ni asumir que una llamada suspendida retorna inmediatamente. La política no espera, asigna memoria ni accede a hardware. Los frames de interrupción y registros permanecen en arquitectura.

## 5. Asignación física y permisos virtuales

Asignar una página física y mapear una dirección virtual son operaciones distintas. Solo el asignador administra disponibilidad física; el módulo virtual coordina mapeos y arquitectura realiza las operaciones específicas de x86-64.

```mermaid
flowchart TD
    REQUEST["Solicitar una página o un mapeo"] --> KIND{"¿Qué operación?"}
    KIND -->|"Asignar"| FREE{"¿Hay una página Usable libre?"}
    FREE -->|"No"| ERROR["Devolver falta de memoria"]
    FREE -->|"Sí"| RESERVE["Marcar página como asignada"]
    RESERVE --> ADDRESS["Devolver su dirección física"]
    KIND -->|"Mapear"| CHECK["Validar dirección, alineación y permisos"]
    CHECK --> PAGING["Actualizar tablas propias mediante arquitectura"]
    PAGING --> ACCESS["Acceso a la dirección virtual"]
    ACCESS --> VALID{"¿Mapeo y permisos permiten el acceso?"}
    VALID -->|"Sí"| OK["Continuar ejecución"]
    VALID -->|"No"| FAULT["Excepción de página: diagnóstico controlado"]
```

Un mapa HHDM existente no significa que una página esté libre. La demo de fallo es controlada y no debe recuperarse inventando permisos. Más adelante los fallos de usuario tendrán tratamiento por proceso; todavía no se está definiendo esa política.

## 6. Observación, control y futura shell

Durante el hito semanal pueden imprimirse instantáneas desde una demo del kernel. Eso no es una shell de usuario. La ruta siguiente describe el sistema final, que requiere ejecución de usuario y llamadas al sistema.

```mermaid
sequenceDiagram
    participant Shell as Futura shell de usuario
    participant Syscall as Frontera de llamadas al sistema
    participant Monitor as Monitor educativo
    participant Module as Subsistema responsable
    Shell->>Syscall: Solicitar observación o control
    Syscall->>Syscall: Validar argumentos y autorización
    Syscall->>Monitor: Solicitud validada
    alt Observación
        Monitor->>Module: Obtener instantánea pública
        Module-->>Monitor: Datos por valor y coherencia documentada
        Monitor-->>Syscall: Resultado de observación
    else Control
        Monitor->>Module: Solicitar cambio soportado
        Module-->>Monitor: Aplicado, no soportado u ocupado
        Monitor-->>Syscall: Resultado de control
    end
    Syscall-->>Shell: Copiar resultado a espacio de usuario
```

La copia y los formatos de la ABI de usuario están pendientes. Ninguna flecha permite exponer punteros del PCB, colas, tablas o bloqueos privados. El monitor obtiene los datos antes de presentarlos y no conserva bloqueos de subsistemas durante la salida.

## 7. PCB y threads: recursos frente a ejecución

El modelo siguiente expresa lo que se debe concretar para el requisito de threads. El PCB administra recursos de un proceso; cada thread necesita su contexto, pila y estado. Compartir recursos no significa compartir la pila de ejecución.

```mermaid
flowchart TB
    PCB["PCB del proceso: ID y ciclo de vida"] --> SPACE["Espacio de direcciones y recursos compartidos"]
    PCB --> T1["Thread 1: estado, pila y contexto propios"]
    PCB --> T2["Thread 2: estado, pila y contexto propios"]
    T1 -->|"Acceso compartido"| SPACE
    T2 -->|"Acceso compartido"| SPACE
    SCHED["Planificador: elige una unidad ejecutable"] --> T1
    SCHED --> T2
    SYNC["Sincronización: protege recursos compartidos"] --> SPACE
```

La política actual devuelve ProcessId; todavía no hay ThreadId ni API de creación de threads. Antes de implementar varios threads por PCB, definir esa frontera y actualizar consumidores juntos. El esquema no afirma que ya exista ese soporte. Las tareas de kernel iniciales permiten probar contextos, pero no sustituyen el diseño de procesos de usuario.

## 8. Shell, E/S y filesystem virtual

Esta vista muestra dos ejemplos de servicios, no el conjunto completo de llamadas. La shell no implementa RAMFS ni accede a dispositivos por sus registros.

```mermaid
flowchart TD
    SHELL["Shell: interpreta un comando"] --> CALL["Llamada al sistema: valida datos de usuario"]
    CALL --> SERVICE{"¿Qué servicio?"}
    SERVICE -->|"Operación de archivo"| VFS["VFS: semántica e identificador de archivo"]
    VFS --> RAMFS["RAMFS: implementación en memoria"]
    RAMFS --> FILE_RESULT["Resultado o error de archivo"]
    SERVICE -->|"Entrada o salida de consola"| IO["Interfaz pública de consola"]
    IO --> DRIVER["Controlador: búfer y acceso mediante arquitectura"]
    DRIVER --> IO_RESULT["Datos, cantidad transferida o error"]
    FILE_RESULT --> RETURN["Retornar resultado validado a la shell"]
    IO_RESULT --> RETURN
```

Las APIs de VFS, consola y usuario todavía están pendientes. RAMFS necesita recursos de memoria y sincronización, sin acceder a sus estructuras privadas. Un archivo en RAMFS no implica persistencia después de reiniciar. La shell debe documentar ese límite.

## 9. Sincronización y demo de deadlock

Ejemplo con dos recursos de **una sola instancia**. Las flechas que salen de un recurso indican a quién está asignado; las que salen de un thread indican qué está esperando. El ciclo se debe obtener de esperas reales de la demo, no de una figura escrita a mano como supuesto resultado.

```mermaid
flowchart LR
    R1["Recurso 1"] -->|"Asignado a"| T1["Thread 1"]
    T1 -->|"Espera"| R2["Recurso 2"]
    R2 -->|"Asignado a"| T2["Thread 2"]
    T2 -->|"Espera"| R1
```

En este escenario, un ciclo de espera implica interbloqueo. Con recursos de varias instancias esa conclusión no se aplica automáticamente. La demo debe mantener disponible el diagnóstico del monitor y explicar cómo finalizarla o reiniciarla. La detección no autoriza terminar procesos sin una política documentada.

El módulo de sincronización posee bloqueos y colas. Deadlock obtiene una instantánea pública coherente de propietarios y esperas; los contadores de SyncMetrics por sí solos no contienen ese grafo. Acordar la nueva API de observación al implementar, sin inspección privada. Una regla de adquisición con orden global puede servir como segundo experimento de prevención sobre la misma carga.

## Cómo usar estos diagramas al implementar

- Leer el diagrama del módulo y su README antes de modificarlo.
- Separar flechas de comportamiento de las reglas de inclusión de headers.
- Implementar y probar una transición o recorrido a la vez.
- Actualizar el diagrama si cambia el comportamiento acordado.
- Registrar en CURRENT_STATE.md qué recorrido funciona realmente; una figura no demuestra una implementación.

La división de trabajo y los puntos de integración están en [el plan de los dos integrantes del OS](../OS_WORK_PLAN.md).
