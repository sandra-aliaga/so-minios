# Mecanismo y políticas de planificación

B3 implementado: mecanismo Round Robin con selección pura y métricas.

## Propósito

Seleccionar el siguiente proceso ejecutable, coordinar la transición a Running
y contar selecciones exitosas. La política es intercambiable sin modificar el mecanismo.

## Responsabilidades

- Consultar candidatos ejecutables al módulo `process` (`get_runnable_entries`).
- Construir el contexto de selección y delegar en la política activa.
- Llamar a `process::start_running()` con el proceso elegido.
- Registrar selecciones exitosas y política activa en `SchedulerMetrics`.
- Gestionar el registro de políticas disponibles.

## Fuera de su alcance

Ser dueño del ciclo de vida de procesos, ejecutar instrucciones de cambio de
contexto (A3/J2) o permitir acceso del monitor a colas privadas.

## API pública

| Función | Descripción |
|---|---|
| `schedule()` | Selecciona el siguiente Runnable y lo pone en Running; devuelve su `ProcessId` o `kInvalidProcessId` |
| `set_policy(PolicyId)` | Cambia la política activa; devuelve `Applied`, `Unsupported` o `Busy` |
| `get_metrics()` | Instantánea de política activa, selecciones exitosas y ejecutables actuales |

El llamador debe asegurarse de que ningún proceso esté en Running antes de llamar a
`schedule()` (ceder con `process::yield_process()` primero en modo cooperativo).

`runnable_count` consulta las métricas actuales de `process`, también después de despertar,
ceder, bloquear o terminar tareas sin una nueva selección. Por compatibilidad el campo
`context_switches` conserva su nombre, pero en B3 cuenta selecciones exitosas: todavía
no hay un cambio físico de contexto. C0/J2 deben concretar su significado al integrar A3.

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

Una CPU, sin interrupciones activas en esta fase. La preempción por timer se
integra en J2; aquí solo se prueba la selección cooperativa.

## Validación

`tests/scheduler/scheduler_rr.cpp`: 10 suites de prueba que cubren tabla vacía,
proceso único, orden de selección, rotación, bloqueados excluidos, terminados
excluidos, métricas tras transiciones, cambio de política y determinismo. `make check`
construye todas las suites host desde cero. Para repetir solo este caso tras compilar,
usar `ctest --test-dir build -R scheduler_rr --output-on-failure`.

## Trabajo futuro

J2: conectar con timer (A2) y cambio de contexto (A3) para preempción real.
B9: añadir FCFS y comparativa con RR con cargas reproducibles.
