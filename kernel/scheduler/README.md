# Mecanismo y políticas de planificación

B3 implementado: mecanismo Round Robin con selección pura y métricas.

## Propósito

Seleccionar el siguiente thread ejecutable, coordinar la transición a Running
y contar selecciones exitosas. La política es intercambiable sin modificar el mecanismo.

## Responsabilidades

- Consultar candidatos ejecutables al módulo `process` (`get_runnable_entries`).
- Construir el contexto de selección y delegar en la política activa.
- Llamar a `process::start_running()` con el thread elegido.
- Registrar selecciones exitosas y política activa en `SchedulerMetrics`.
- Gestionar el registro de políticas disponibles.

## Fuera de su alcance

Ser dueño del ciclo de vida de procesos, ejecutar instrucciones de cambio de
contexto directamente en la política o permitir acceso del monitor a colas privadas.

## API pública

| Función | Descripción |
|---|---|
| `schedule()` | Selecciona el siguiente Runnable y lo pone en Running; devuelve su `ThreadId` o `kInvalidThreadId` |
| `set_policy(PolicyId)` | Cambia la política activa; devuelve `Applied`, `Unsupported` o `Busy` |
| `get_metrics()` | Instantánea de política activa, selecciones exitosas y ejecutables actuales |

El llamador debe asegurarse de que ningún thread esté en Running antes de llamar a
`schedule()` (ceder con `process::yield_thread()` primero en modo cooperativo).

`runnable_count` consulta las métricas actuales de `process`, también después de despertar,
ceder, bloquear o terminar tareas sin una nueva selección. Por compatibilidad el campo
`context_switches` conserva su nombre y cuenta selecciones exitosas.
El runtime J2 registra los despachos físicos por separado en `RuntimeSnapshot`.

## Políticas implementadas

| PolicyId | Archivo | Criterio de selección |
|---|---|---|
| `RoundRobin` | `src/policies/round_robin.cpp` | Menor `ready_sequence` (más antiguo en cola) |

FCFS y Lottery están declarados en `PolicyId` pero devuelven `Unsupported` hasta implementarse (B9).

## Separación de responsabilidades

```
process module  ──→  get_runnable_entries()  ──→  mecanismo (scheduler.cpp)
                                                        │
                                              SelectionContext (vista inmutable)
                                                        │
                                               política (rr_select)
                                                        │
                                              process::start_running(chosen)
```

El módulo `process` posee el estado. El mecanismo coordina. La política solo elige.

## Dependencias

`process` (público). No depende del monitor, la shell ni headers privados de arquitectura.

## Modelo de concurrencia

Una CPU. Las operaciones de selección/estado requieren IF=0. J2 protege las
operaciones de tareas, restaura su IF al reanudar y despacha desde una pila propia.

## Validación

`tests/scheduler/scheduler_rr.cpp`: 10 suites de prueba que cubren tabla vacía,
thread único, orden de selección, rotación, bloqueados excluidos, terminados
excluidos, métricas tras transiciones, cambio de política y determinismo. `make check`
construye todas las suites host desde cero. Para repetir solo este caso tras compilar,
usar `ctest --test-dir build -R scheduler_rr --output-on-failure`.

## Trabajo futuro

J2 conecta timer y contextos en `runtime.cpp`; consultar su revisión y evidencia.
B9: añadir FCFS y comparativa con RR con cargas reproducibles.

## Coordinador J2

`runtime.hpp` publica inicialización cooperativa o preemptiva, creación previa de tareas,
`run_tasks`, cesión, bloqueo, espera en ticks y despertar. `create_task` valida y prepara
recursos mediante process. El callback PIT solo entrega ticks; el hook posterior al EOI
suspende al agotar el quantum conservando el frame IRQ completo. El dispatcher aplica
las transiciones públicas antes de `schedule` y libera una tarea solo desde su pila.
Sin ejecutables espera IRQ si quedan bloqueados; sin tareas retorna.

`RuntimeSnapshot` separa despachos, preempciones, cesiones, bloqueos, terminaciones y
esperas idle. `context_switches` de B3 sigue contando selecciones. Consultar
[ADR-009](../../docs/decisions/ADR-009-preemptive-runtime.md) y
[J2_RUNBOOK](../../docs/boot/J2_RUNBOOK.md) para contratos, métricas y límites.

## Evolución B5

La unidad planificable es ThreadId y las políticas reciben `RunnableThread`. `create_task`
conserva su interfaz de callback, pero devuelve ThreadCreateResult y usa un PCB de kernel
propio de la ejecución, liberado al finalizar. `create_user_task` recibe un PCB de usuario
preparado, entrada relativa y handler de prueba. Todas las creaciones preceden a run_tasks.

Antes de despachar se seleccionan raíz y contexto de usuario, incluida TSS.RSP0 por thread.
Al volver se desconecta el contexto y se restaura la raíz supervisora antes de modificar
estados/liberar recursos. La continuación IRQ permanece en la pila de privilegios del
thread interrumpido. `RuntimeSnapshot.user_faults` cuenta salidas por fallo CPL 3, no todos
los fallos de página. Los callbacks de prueba siguen con IF=0 y no bloquean ni cambian
contexto; el dispatcher de servicios corresponde a B6. Ver ADR-012 y B5_RUNBOOK.
