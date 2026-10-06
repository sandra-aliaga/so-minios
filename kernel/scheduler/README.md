# Mecanismo y políticas de planificación

Fase 0: solo existe la base del repositorio. No hay implementación ejecutable.

## Propósito

Planificar la ejecución de procesos en MiniOS.

## Responsabilidades

Coordinar selección de procesos ejecutables, planificación por temporizador, control de políticas y mediciones.

## Fuera de su alcance

Ser dueño del ciclo de vida de procesos, implementar instrucciones de CPU o permitir acceso del monitor a colas privadas.

## API pública

`include/minios/scheduler/scheduler.hpp`, `scheduler_policy.hpp` y `metrics.hpp` establecen la frontera. Las políticas usan callbacks mediante punteros a función sobre vistas inmutables `RunnableProcess`. No hay implementación.

## Dependencias

Identificadores públicos de procesos y vistas de candidatos; futuras interfaces de temporizador y contexto de arquitectura. Nunca depender del monitor ni de la shell.

## Estado bajo su responsabilidad

Futuras colas de ejecución, política activa, estado privado de políticas y contadores. El ciclo de vida pertenece a `process`.

## Invariantes

Solo pueden seleccionarse procesos ejecutables. La selección no modifica descriptores. Los cambios de política usan la API de control, sin escribir directamente en colas.

## Modelo de concurrencia

Los callbacks no pueden modificar las vistas. Documentar vida útil, orden de bloqueos entre proceso y planificador, enmascaramiento de IRQ y selección sin espera antes de implementar.

## Métricas expuestas

`SchedulerMetrics` declara política activa, cambios de contexto y cantidad de procesos ejecutables. La recopilación y las lecturas coherentes están pendientes; las mediciones de tiempos son futuras.

## Comportamiento ante errores

Una entrada sin candidatos produce ausencia de selección. Los cambios inválidos o no soportados necesitan resultados recuperables; una cola corrupta viola invariantes.

## Cómo ampliar el módulo

Añadir cada política en `src/policies`, con pruebas de selección pura y metadatos documentados. Separar despacho y cambio de contexto de FCFS, Round Robin y Lottery.

## Trabajo futuro

Mecanismo base, FCFS, Round Robin, Lottery, cambios seguros durante la ejecución y comparaciones reproducibles.

## Trabajo en paralelo y vista visual

Consultar el [plan del OS](../../docs/OS_WORK_PLAN.md) para responsabilidades y prerrequisitos, y los [diagramas de comportamiento](../../docs/architecture/diagrams.md) para selección y cambio de contexto (apartado 4). Son recorridos esperados, no funcionalidad implementada.
