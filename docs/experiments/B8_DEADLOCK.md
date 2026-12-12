# B8: detección de deadlocks reproducible

## Alcance y preparación

La variante `kernel_deadlock` ejecuta tres tareas cooperativas en una CPU con
espacio de direcciones compartido. Produce un interbloqueo real entre dos threads y dos
mutexes, lo detecta mediante el grafo de espera público y emite un marcador de éxito.
No usa xv6, no hardcodea el resultado ni mata threads.

Desde la raíz, con las dependencias de SETUP.md y QEMU >= 9:

```sh
make format-check
make check
make smoke
```

`make smoke` incluye también los otros recorridos. El log queda en
`build/smoke/deadlock/serial.log`. Para repetir solo B8 después de construir:

```sh
python3 -c '
import runpy, sys
from pathlib import Path
sys.path.insert(0, "scripts")
runpy.run_path("scripts/smoke-qemu.py")["run_case"](Path("build").resolve(), "deadlock", 30)
'
```

Cada ejecución arranca una VM nueva con `initialize_runtime(false, 2)`. No existe
aleatoriedad ni tráfico externo: la demo es determinista. No versionar logs, ELF ni
imágenes. Anotar revisión de Git y versiones del compilador/QEMU/OVMF al compartir.

## Carga y secuencia de ejecución

| Fase | task_a | task_b | monitor |
|---|---|---|---|
| inicio | Runnable | Runnable | Runnable |
| adquisición_a | Adquiere M1, cede la CPU | Runnable | Runnable |
| adquisición_b | Runnable | Adquiere M2, cede la CPU | Runnable |
| primera detección | Runnable | Runnable | Ejecuta detect → sin ciclo, cede |
| bloqueo_a | Intenta M2, se bloquea | Runnable | Runnable |
| bloqueo_b | Blocked (M2.waiters) | Intenta M1, se bloquea | Runnable |
| detección final | Blocked (M2.waiters) | Blocked (M1.waiters) | Detecta ciclo, imprime marcador, halt |

El planificador cooperativo es RR con dos slots por tarea. La secuencia es determinista
porque los yields de task_a y task_b garantizan que el monitor siempre se ejecuta en
los momentos correctos.

## Estructura del grafo de espera

Tras los dos bloqueos, `get_wait_edges` devuelve dos arcos `{waiter, holder, resource}`:

```
task_a → task_b   (task_a espera M2 que posee task_b)
task_b → task_a   (task_b espera M1 que posee task_a)
```

El DFS de `detect_deadlocks` encuentra el ciclo `task_a → task_b → task_a` en la
primera pasada. `cycle_length` es 2 y `cycle_resources` indica qué mutex espera cada
thread del ciclo.

## Marcadores esperados

```text
MINIOS_DEADLOCK_CYCLE t<A>->M<2>->t<B> t<B>->M<1>->t<A>
MINIOS_DEADLOCK_OK detected=1 incomplete=0 cycle=2 tasks=2
```

La primera línea es la instantánea pública del ciclo observado: cada tramo
`t<waiter>->M<mutex>->t<holder>` es un arco real. Los números concretos dependen del
orden de creación (en esta variante son deterministas). El runner exige la segunda
línea; si no aparece antes del timeout (30 s), `smoke-qemu.py` falla con el log.

El marcador solo se imprime si el ciclo detectado es exactamente el esperado: dos
threads distintos (task_a y task_b), instantánea completa, task_a esperando M2 y task_b
esperando M1. Cualquier otra cosa llama a `panic` y no llega al marcador. task_a y task_b
también llaman a `panic` si `lock_mutex` retornara sin que el otro libere su mutex, lo
que demostraría que la espera no era real.

### Salida legible para la demostración

Además de los marcadores, la demo narra cada paso y explica el ciclo. Salida real en QEMU con
el loader propio:

```text
== Demo: detección de interbloqueo (deadlock) ==
  Dos tareas toman dos mutex en orden inverso; un monitor busca ciclos
  en el grafo de espera.

  t1 toma M1
  t2 toma M2
  Monitor: todavía no hay esperas, no hay ciclo
  t1 pide M2 ... queda esperando
  t2 pide M1 ... queda esperando
  Monitor: busca ciclos en el grafo de espera
MINIOS_DEADLOCK_CYCLE t2->M1->t1 t1->M2->t2

  Interbloqueo detectado: ciclo de 2 tareas
    t2 espera M1, que tiene t1
    t1 espera M2, que tiene t2

           espera M1
      t2 ----------> t1
       ^             |
       +-------------+
           espera M2

  Ninguna puede avanzar. No hay recuperación: reiniciar la VM para repetir.

MINIOS_DEADLOCK_OK detected=1 incomplete=0 cycle=2 tasks=2
```

`lock_mutex` no retorna cuando la tarea se bloquea, así que cada tarea imprime "pide ..."
antes de llamarlo. El runtime de esta variante es cooperativo: imprimir no cambia el
intercalado de las tareas. La explicación del ciclo usa los mismos datos de
`DeadlockResult` que `MINIOS_DEADLOCK_CYCLE`.

Tras el marcador, la demo llama a `halt_forever()`: desactiva interrupciones (`cli`)
antes del bucle `hlt`, de modo que la VM queda detenida sin volver a ejecutar código.
El runner termina el proceso QEMU tras detectar el marcador.

## Grafo público, no colas privadas

`detector.cpp` solo incluye `minios/deadlock/detector.hpp` y `minios/sync/wait_snapshot.hpp`.
No importa ni referencia estructuras internas del módulo sync. El contrato de
`get_wait_edges` es la única interfaz cruzada: llena un buffer externo con arcos
`{waiter, holder, resource}` extraídos de las colas reales del mutex mientras IF está
desactivado. Con la espera de B7, un thread solo está en la cola mientras espera de
verdad (`lock_mutex` no retorna hasta recibir la propiedad), así que cada arco es real.
La detección es read-only: no llama a `terminate_thread`, `block_thread`, `wake_task`
ni ninguna función que modifique estado de procesos.

## Snapshot incompleto

`get_wait_edges(buffer, capacity)` devuelve `{written, total}`: nunca escribe más de
`capacity` arcos, pero `total` cuenta todos los arcos reales. Si `total > written`, la
instantánea está incompleta.

El detector no confunde "no vi el ciclo" con "no hay ciclo": `DeadlockResult.incomplete`
se activa si faltan arcos o si el grafo excede `kMaxNodes`. Las reglas son:

| detected | incomplete | Significado |
|---|---|---|
| 0 | 0 | Sin interbloqueo en la instantánea completa |
| 1 | 0 o 1 | Ciclo real (una instantánea coherente no inventa arcos) |
| 0 | 1 | No concluyente: repetir con más capacidad |

La suite host `deadlock_detect` lo comprueba con arcos reales de mutex (capacidad 0, 1 y
completa sobre un ciclo de dos threads: con un solo arco el resultado es `incomplete`,
no "sin deadlock") y con grafos sintéticos sobre `analyze_wait_graph`: ciclo de tres con
una rama externa, cadena larga sin ciclo, ciclo dentro de una instantánea incompleta,
desborde de nodos e identificadores inválidos.

Los límites salen de la tabla de threads (`process::kMaxThreads` = 32): cada thread
bloqueado espera un único mutex, así que el grafo real tiene como máximo 32 nodos y
32 arcos y `detect_deadlocks` siempre lo captura completo.

## Detección frente a prevención; límites con recursos multiinstancia

La detección de ciclos identifica interbloqueos ya formados, pero no los evita ni los
resuelve. Este módulo solo notifica: la política de recuperación (abortar un thread,
liberar recursos en orden inverso, reintentar) queda fuera del alcance de B8.

**Regla de orden global como prevención.** En sistemas con recursos de instancia única,
imponer un orden total sobre los identificadores de mutex (p. ej., adquirir siempre en
orden ascendente de ID) evita ciclos por construcción: ningún thread puede esperar un
recurso que tiene un ID menor que el que ya posee. Esta regla es sencilla y sin overhead
en tiempo de ejecución, pero exige que todo el código de usuario respete el orden, lo
que a menudo requiere reorganizar la lógica de adquisición.

**Por qué la detección de ciclos no basta para recursos multiinstancia.** Cuando un
recurso puede tener varios titulares simultáneos (por ejemplo, un semáforo contador o
un read-write lock con múltiples lectores), el grafo de espera ya no es de un arco por
waiter hacia un único holder: basta con que *cualquier* titular libere una instancia para
que el waiter avance. En ese modelo un ciclo es condición necesaria pero no suficiente:
puede haber ciclo sin interbloqueo (falso positivo), porque un titular fuera del ciclo
puede liberar una instancia y romperlo. Para esos recursos se necesita un algoritmo de
detección con vectores de disponibles/asignados/solicitudes (tipo banquero), no solo
buscar ciclos. MiniOS implementa mutexes de
exclusión mutua estricta (un único propietario), por lo que el modelo de un arco por
espera es correcto en este contexto. No extender estas conclusiones a semáforos contadores
ni a otras primitivas sin revisar el modelo del grafo.

## Módulo monitor de B4

El módulo `kernel/monitor/` (snapshots de B4) no está enlazado en la variante `deadlock`;
la demo no captura métricas de scheduler ni de memoria. El monitor sigue disponible en
las variantes `observe`, `threads` y `syscalls` sin modificaciones. Si se requiere
observar el estado del planificador durante el deadlock, se puede enlazar añadiendo
`kernel/monitor/src/snapshot.cpp` y `kernel/monitor/src/output.cpp` a las fuentes de
`kernel_deadlock` en CMakeLists.txt: las APIs son ortogonales y no entran en conflicto.

## Límites conocidos

- Una CPU; sin SMP ni aislamiento de espacio de usuario.
- Máximo `kMaxWaitEdges`, `kMaxNodes` y `kMaxCycleLength` = `process::kMaxThreads` (32).
  Si se superan, el resultado se marca `incomplete` en vez de omitir datos en silencio.
- Se informa un solo ciclo por llamada (el primero que encuentra el DFS).
- La detección no desbloquea ni elimina threads (no hay política de recuperación): la VM
  permanece en deadlock tras el marcador. **Reinicio controlado:** el runner termina QEMU
  al ver el marcador y cada ejecución arranca una VM nueva desde cero, de modo que repetir
  la demo siempre parte del mismo estado.
- No se detectan deadlocks con semáforos contadores ni otros recursos multiinstancia
  (ver sección anterior).
