# Experimentos de interbloqueo

B8 implementa detección de interbloqueos por ciclos sobre el grafo de espera real de los
mutex de B7. Solo observa y diagnostica: no mata threads, no libera recursos ni aplica
políticas de recuperación.

## API pública

`include/minios/deadlock/detector.hpp`:

- `detect_deadlocks()` captura la instantánea pública de sync (`sync::get_wait_edges`) y
  la analiza. Devuelve `DeadlockResult` con `detected`, `incomplete`, el ciclo
  (`cycle`) y el mutex que espera cada thread del ciclo (`cycle_resources`).
- `analyze_wait_graph(edges, count, total)` es la lógica pura (DFS iterativo sin heap) y
  permite probar grafos sintéticos en host.

## Dependencias

Solo APIs públicas: `minios/sync/wait_snapshot.hpp` y los identificadores de process.
No inspecciona colas privadas de sync ni estados internos del scheduler.

## Invariantes

- Un ciclo encontrado es real: la instantánea se toma con IF desactivado en una CPU y cada
  arco corresponde a un thread que espera de verdad en la cola de un mutex.
- `incomplete` distingue datos incompletos de "sin ciclo": si faltan arcos o nodos,
  `detected == false` no es concluyente.
- Límites derivados de `process::kMaxThreads` (32 nodos/arcos/longitud de ciclo).

## Modelo de concurrencia

Una CPU. `get_wait_edges` desactiva IF mientras copia; el análisis trabaja sobre la copia
y no toma mutex, así que no puede crear nuevos ciclos ni esperar. Llamable desde una tarea
o desde el kernel; no desde IRQ (recorre las tablas de sync).

## Alcance y límites

Válido para recursos de instancia única (mutex con un solo propietario). Con recursos
multiinstancia (semáforos contadores, lectores múltiples) un ciclo no basta para afirmar
interbloqueo. Se informa un ciclo por llamada.

## Validación

- Host: `deadlock_detect` (arcos reales de mutex y grafos sintéticos, incluidos casos
  incompletos).
- QEMU: variante `deadlock` (`MINIOS_DEADLOCK_OK detected=1 incomplete=0 cycle=2 tasks=2`).

Ver [B8_DEADLOCK.md](../../docs/experiments/B8_DEADLOCK.md) para la demo, la secuencia, la
comparación con la prevención por orden global y el reinicio controlado.
