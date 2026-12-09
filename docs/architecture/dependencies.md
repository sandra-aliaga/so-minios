# Dirección de dependencias

En el diagrama, `A -> B` significa que **A puede usar la API pública de B**. Por ejemplo, `scheduler -> process` permite que el planificador llame a funciones públicas del gestor de procesos. La flecha `->` indica esa dependencia; no representa el orden de ejecución ni permite incluir headers privados. Las fronteras se conservan al integrar; J2 implementa la ruta scheduler → process/arquitectura/timer de ADR-009.

```text
boot/custom o adaptador Limine -> BootInfo compartido
arch/x86_64                   -> BootInfo compartido
inicialización de core        -> arch, drivers, debug, APIs públicas de inicialización
mecanismo de scheduler        -> políticas, process, contexto de arch, temporizador
políticas de scheduler        -> tipos públicos de política y candidatos
process                       -> memory, metadatos de contexto de arch
sync / IPC                    -> APIs públicas de bloqueo y estado de process
memoria virtual               -> memoria física, paginación de arch
heap                          -> APIs de asignación de memoria
políticas de reemplazo        -> tipos públicos de candidatos de memory
RAMFS                         -> contrato público VFS, memory
syscall                       -> APIs públicas de process, IPC, VFS, sync, monitor
monitor                       -> APIs públicas de observación, arch (exclusión IRQ), sink de salida
shell / demos de usuario      -> futura ABI de llamadas al sistema
```

El código de inicialización coordina los módulos. Los módulos inicializados no deben depender del código que los inicializa. Pueden consumir declaraciones mínimas de pánico e invariantes sin arrastrar dependencias de coordinación. El registro de depuración evita depender de subsistemas superiores; la inicialización conecta destinos de salida mediante interfaces acotadas.

## Evitar ciclos entre procesos y planificador

El gestor de procesos posee transiciones de estado y publica identificadores y metadatos estables. El mecanismo del planificador coordina el despacho y llama a la API de procesos. Las llamadas que bloquean, operaciones de sincronización y manejadores de interrupciones llegan al planificador mediante una entrada explícita de coordinación; `process` no importa su implementación. Los eventos pueden devolverse al coordinador o entregarse mediante un callback acordado. ADR-009 concreta el protocolo de J2: frame IRQ retenido, hook posterior al EOI y transiciones en la pila del dispatcher.

Las políticas reciben candidatos elegibles y devuelven una selección. No leen la tabla de procesos, no llaman al monitor y no realizan cambios de contexto. La coordinación de bloqueo y despertar debe preservar atómicamente las invariantes de estados y colas según el contrato de concurrencia futuro.

## Dependencias prohibidas

Planificador, memoria, procesos, VFS y sincronización no dependen del monitor ni de la shell. El monitor no accede a estado privado. El código de usuario no incluye headers privados ni invoca directamente APIs C++ del kernel. Los headers de un loader concreto no entran en módulos genéricos. Las operaciones de puertos y registros permanecen en arquitectura.

Las métricas son instantáneas por valor o copias acotadas documentadas, no objetos internos mutables compartidos. El control valida cambios mediante el módulo responsable; cambiar política no puede eludir la propiedad del estado ejecutable.

## Futura frontera de ABI

La ABI de entrada int 0x80 está implementada en A4 según ADR-010 y es distinta de las declaraciones C++ internas. B6 implementa servicios mínimos según ADR-013, para revisión. Exponer el monitor requiere autorización, validación y reglas de copia de instantáneas mediante llamadas al sistema. La fase 6 puede preparar el monitor, pero una shell de usuario necesita los fundamentos de llamadas y ejecución previstos para la fase 7. No introducir una shell dentro del kernel como atajo sin documentar.

Revisar nuevas dependencias con la [lista de revisión](../CODE_REVIEW_CHECKLIST.md). Registrar cambios importantes en ADRs y actualizar los README afectados.

## Captura B4

ADR-011 concreta la observación en una CPU: el monitor copia APIs públicas con IRQ
suspendidas y restaura IF; la presentación posterior usa un callback sin depender de COM1.
La demo en `benchmarks/scheduler` coordina runtime, captura y salida serial. No introduce
dependencias desde procesos, memoria o scheduler hacia monitor ni acceso a sus privados.

## PCB y threads B5

ADR-012 separa propiedad de recursos (PCB) y unidad ejecutable (ThreadId). Scheduler
consume APIs públicas de threads y arquitectura para raíz/contexto por despacho. Process
usa UserAddressSpace para sus páginas y tablas; no importa scheduler. Monitor observa
copias separadas de procesos/threads. Solo el coordinador retiene préstamos de contexto,
y vuelve a raíz/pila supervisora antes de liberar; no se añaden dependencias circulares.

## Servicios B6

Syscall resuelve el proceso desde el thread actual; no recibe PCB ni direcciones privadas
del usuario. Process/memory validan y copian buffers por sus APIs públicas. Core conecta
Console a los accesos públicos COM1; el backend recibe buffers kernel, sin referencias
retenidas. El usuario solo incluye contratos compartidos y wrappers int 0x80. Exit retorna
al coordinador por Stop; no introduce dependencia de process hacia syscall ni callbacks
que bloqueen. ADR-013 mantiene una CPU/IF=0 y consola no bloqueante.

## Shell A5

User/shell incluye contratos compartidos y wrappers de usuario. El ejecutable tiene enlace
propio y no incluye headers del kernel. Core solo carga la imagen embebida y conecta B6;
no analiza comandos ni presenta su estado. Parser y edición tienen pruebas host sin ejecutar
int 0x80. La ejecución C++ y sus wrappers se comprueban en CPL 3 mediante QEMU.

## Espera B7

Sync llama al coordinador público para current_task/block_current/wake_task y a APIs
públicas de process para validar/copiar estado. Arquitectura conserva IF en secciones
acotadas; el coordinador suspende y cambia estado sobre su propia pila. Scheduler no
importa sync ni process importa scheduler. ADR-017 documenta propiedad, cola y vida útil.

## VFS/RAMFS A6

VFS valida rutas y delega el almacenamiento en RAMFS, usando tipos compartidos de fs.
RAMFS recibe callbacks de memoria; core los conecta al asignador físico público. Fs no
lee puertos ni registros y no depende de process, syscall o shell. Syscall valida/copía
rutas y datos mediante process antes de llamar a VFS. El usuario solo ve wrappers y
DirectoryEntry compartida, sin referencias privadas. El perfil exige exclusión externa;
B7 corregida y la coordinación concurrente siguen pendientes de aceptación (ADR-016).
