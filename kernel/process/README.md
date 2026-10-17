# Gestión de procesos

B2 implementado: descriptores privados, máquina de estados y ciclo de vida completo.

## Propósito

Gestionar los procesos del kernel monolítico modular de MiniOS: identificadores, estados,
transiciones de ciclo de vida y observación sin exponer el descriptor interno.

## Responsabilidades

- Identificadores únicos y monotónicos (nunca se reutilizan).
- Tabla de descriptores privados con capacidad fija (`kMaxProcesses = 32`).
- Máquina de estados: New → Runnable ↔ Running ↔ Blocked; cualquier estado → Terminated.
- Métricas en tiempo real de procesos ejecutables, en ejecución y bloqueados.
- Entradas ejecutables para el mecanismo de planificación (`get_runnable_entries`).

## Fuera de su alcance

Elegir la política de planificación, ejecutar instrucciones de cambio de contexto,
gestionar recursos de procesos de usuario (B5) o dar formato a la salida de la shell.

## API pública

`include/minios/process/process.hpp` define el ciclo de vida completo:

| Función | Transición |
|---|---|
| `create_process()` | → New |
| `make_runnable(id)` | New \| Blocked → Runnable |
| `start_running(id)` | Runnable → Running |
| `yield_process(id)` | Running → Runnable |
| `block_process(id)` | Running → Blocked |
| `terminate_process(id)` | cualquier activo → libera ranura |
| `get_snapshot(id)` | lectura por valor; no expone PCB |
| `get_runnable_entries(buf, cap)` | vista para el mecanismo de planificación |
| `get_metrics()` | contadores de estado en tiempo real |

Las transiciones inválidas devuelven `ProcessError::InvalidTransition`. Los IDs
desconocidos devuelven `ProcessError::InvalidId`. La tabla llena devuelve
`ProcessError::TableFull`.

## Dependencias

No depende del planificador ni de la arquitectura. El planificador consume
`RunnableEntry` sin conocer el descriptor interno. Los contextos de ejecución
(A3/J2) se conectarán al descriptor en la siguiente fase.

## Estado bajo su responsabilidad

Tabla global `g_table[kMaxProcesses]`, contador de IDs `g_next_id` y métricas
`g_metrics`. Todo acceso desde una sola CPU con IF=0 en esta fase.

## Invariantes

- Cada proceso en estado Running pertenece a una sola CPU.
- Un proceso Blocked no aparece en `get_runnable_entries`.
- Un ID devuelto por `terminate_process` no es válido después de la llamada.
- Los contadores de métricas reflejan exactamente los estados activos.

## Modelo de concurrencia

Una CPU, sin interrupciones activas durante las transiciones en esta fase.
Antes de usar desde contextos con IF=1 o SMP habrá que añadir secciones críticas.

## Validación

`tests/scheduler/process_lifecycle.cpp`: ocho suites de prueba que cubren el ciclo
completo, transiciones inválidas, IDs incorrectos, tabla llena, métricas, entradas
ejecutables y orden de secuencia. `make check` construye la suite desde cero. Para repetir solo este caso tras compilar,
usar `ctest --test-dir build -R process_lifecycle --output-on-failure`.

## Trabajo futuro

B3 ya está integrado y consume `get_runnable_entries` mediante el mecanismo Round Robin. La propuesta ADR-008 de C0 rige la conexión futura de contextos.
B5: separación real de PCB y thread, recursos de proceso de usuario.
J2: conexión de contextos de arquitectura (A3) con el ciclo de vida de procesos.

## Recursos de tareas J2

`kernel_task.hpp` añade creación con pila estática de 16 KiB y contexto propio,
metadatos de entrada, préstamo del contexto al coordinador y comprobación de canarios.
La capacidad sigue siendo 32. Las nuevas tareas salen New; el coordinador las publica
Runnable. Los callbacks inválidos y la tabla llena dejan errores sin ID utilizable.
`terminate_process` rechaza Running si hay contexto; el dispatcher vuelve a su pila
antes de bloquear y liberar la ranura. Los préstamos caducan al terminar el ID.
B2 conserva los descriptores lógicos para sus pruebas. No hay dependencia hacia scheduler.
Todas las operaciones requieren una CPU e IF=0; las pilas no tienen guardas.
Consultar [ADR-009](../../docs/decisions/ADR-009-preemptive-runtime.md).
