# B9: comparación reproducible de políticas de planificación

## Objetivo y alcance

Comparar **FCFS** (no preemptivo), **Round Robin** (preemptivo por quantum) y **Lottery**
(preemptivo con sorteo determinista por semilla fija, incluido como extra) sobre la misma
carga CPU-bound real en QEMU. Se distinguen corrección del mecanismo, equidad/respuesta y
costo de cambios de contexto. El reemplazo de páginas queda fuera de este paquete.

## Coherencia entre política y mecanismo

`SchedulerPolicy` declara explícitamente `preempts_on_quantum` y `scheduler::active_policy_preempts()`
publica ese atributo al coordinador (`kernel/scheduler/src/runtime.cpp`) sin acoplarlo a un
`PolicyId` concreto (conservando ADR-003):

| Política | `preempts_on_quantum` | Selección |
|---|---|---|
| `Fcfs` | `false` | Menor `ready_sequence`; corre hasta bloquearse, ceder o terminar |
| `RoundRobin` | `true` | Menor `ready_sequence`; expira al agotar `quantum` ticks |
| `Lottery` | `true` | Sorteo ponderado por `tickets` con xorshift64; expira al agotar `quantum` ticks |

`scheduler::set_policy(PolicyId)` cambia la política activa por el control público soportado.
`scheduler::reset_metrics()` reinicia `context_switches` entre corridas y
`scheduler::set_random_seed(uint64_t)` fija la semilla de Lottery (`0` restaura la semilla por
defecto para evitar el estado absorbente cero de xorshift64).

## Carga, unidades y reinicio de contadores

La variante `kernel_compare` (`benchmarks/scheduler/comparison_demo.cpp`) ejecuta tres corridas
consecutivas dentro de QEMU (`q35`, TCG, una CPU, 256 MiB, OVMF):

- **Tareas:** 3 threads de kernel sin cesión voluntaria (`T0`, `T1`, `T2`), creados en ese orden.
- **Ráfagas activas (`kBurstTicks`):** `T0 = 10` ticks, `T1 = 3` ticks, `T2 = 3` ticks.
- **Unidad de tiempo:** ticks del PIT a **100 Hz** (**10 ms por tick**). Cada tarea lee el par
  `(dispatches, ticks)` con `IF=0` para contar únicamente los ticks transcurridos mientras ella
  está en ejecución, sin acreditarse ticks consumidos por otras tareas durante una preempción.
- **Quantum:** `kQuantumTicks = 3` ticks (30 ms) con `initialize_runtime(true, 3)` en las tres
  corridas (incluyendo FCFS, para demostrar que FCFS no preempta aunque el timer esté activo).
- **Semilla de Lottery:** `0x5eed1234cafe9001` (con 1 ticket uniforme por thread).
- **Reinicio entre corridas:** `drivers::timer::initialize` reinicia `ticks = 0`,
  `initialize_runtime` reinicia `RuntimeSnapshot`, `scheduler::reset_metrics()` reinicia
  `context_switches = 0` y `scheduler::set_random_seed` fija la semilla antes de cada política.

## Reproducción

Desde la raíz del repositorio:

```sh
make format-check
make check
make test
```

Para repetir solo el benchmark B9 tras compilar:

```sh
cmake --build build --target kernel_compare
python3 -c '
import runpy, sys
from pathlib import Path
sys.path.insert(0, "scripts")
runpy.run_path("scripts/smoke-qemu.py")["run_case"](Path("build").resolve(), "compare", 30)
'
cat build/smoke/compare/serial.log
```

## Salida real observada en QEMU

Salida capturada de `build/smoke/compare/serial.log` (GCC 16.2.1, QEMU x86_64/TCG, OVMF):

```text
== Demo: comparación de planificadores (FCFS, Round Robin, Lottery) ==
  Las tres políticas ejecutan la misma carga: T0 = 10 ticks de CPU, T1 = 3, T2 = 3, quantum = 3 ticks.

MINIOS_BENCH_RUN policy=fcfs quantum=3 tasks=3 dispatches=3 preemptions=0 switches=3 order=0,1,2 resp=1,11,14 turn=11,14,17 total_resp=26 total_turn=42
MINIOS_BENCH_RUN policy=round_robin quantum=3 tasks=3 dispatches=9 preemptions=6 switches=9 order=1,2,0 resp=0,3,6 turn=22,13,14 total_resp=9 total_turn=49
MINIOS_BENCH_RUN policy=lottery seed=0x5eed1234cafe9001 quantum=3 tasks=3 dispatches=9 preemptions=6 switches=9 order=1,2,0 resp=0,9,16 turn=22,16,20 total_resp=25 total_turn=58

  Resultado (en ticks; 1 tick = 10 ms)
  Respuesta: hasta que la tarea corre por primera vez. Turnaround: hasta que termina.

  Política      Preempciones   Respuesta total   Turnaround total   Orden de fin
  -----------   ------------   ---------------   ----------------   ------------
  FCFS                   0                26                 42 *   T0 T1 T2
  Round Robin            6                 9 *               49     T1 T2 T0
  Lottery                6                25                 58     T1 T2 T0

  * = menor valor de la columna (mejor).

  Por tarea (respuesta / turnaround)
                    T0 (larga)    T1 (corta)    T2 (corta)
  FCFS             1 / 11       11 / 14       14 / 17
  Round Robin      0 / 22        3 / 13        6 / 14
  Lottery          0 / 22        9 / 16       16 / 20

  Conclusiones
  - FCFS no expulsa: T1 y T2 esperan a que termine T0 (efecto convoy).
  - Round Robin reparte la CPU por quantum: responde antes y las tareas
    cortas terminan antes que la larga.

MINIOS_SCHED_COMPARE_OK policies=3 fcfs_preempt=0 rr_preempt=real lottery_seed=fixed convoy=observed
```

Las líneas `MINIOS_BENCH_RUN` y `MINIOS_SCHED_COMPARE_OK` son la evidencia que comprueba
`scripts/smoke-qemu.py`. El resumen intermedio solo facilita la lectura en la demostración: sus
valores salen de las mismas corridas y sus conclusiones se imprimen después de verificar las
reglas de cada política.

## Análisis comparativo (corrección, equidad y tiempos)

| Política | Despachos | Preempciones | Orden de fin | Respuesta `T0,T1,T2` (ticks) | Respuesta total | Retorno `T0,T1,T2` (ticks) | Retorno total |
|---|---:|---:|---|---|---:|---|---:|
| **FCFS** | 3 | 0 | `0, 1, 2` | `1, 11, 14` | 26 (260 ms) | `11, 14, 17` | 42 (420 ms) |
| **Round Robin** | 9 | 6 | `1, 2, 0` | `0, 3, 6` | 9 (90 ms) | `22, 13, 14` | 49 (490 ms) |
| **Lottery** (semilla fija) | 9 | 6 | `1, 2, 0` | `0, 9, 16` | 25 (250 ms) | `22, 16, 20` | 58 (580 ms) |

1. **Corrección:**
   - **FCFS** mantiene `preemptions = 0` y `dispatches = 3` (1 por tarea) aunque el timer PIT
     dispare interrupciones cada 10 ms con `preemptive = true`. Completa estrictamente en orden
     `0, 1, 2`.
   - **Round Robin** y **Lottery** ejecutan preempciones reales (`preemptions = 6`,
     `dispatches = 9`), coincidiendo `scheduler::get_metrics().context_switches` con
     `RuntimeSnapshot.dispatches` en las tres corridas.
2. **Equidad y tiempo de respuesta:**
   - En **FCFS** aparece el **efecto convoy**: `T0` (larga) retiene la CPU hasta terminar,
     retrasando el primer despacho de `T1` y `T2` hasta los ticks 11 y 14 (`total_resp = 26`).
   - **Round Robin** reparte la CPU en turnos deterministas de 3 ticks: `T1` y `T2` arrancan en
     los ticks 3 y 6 (`total_resp = 9`, casi 3× menos espera inicial) y terminan antes que `T0`
     (`13` y `14` frente a `22`).
   - **Lottery** con tickets uniformes ofrece equidad probabilística en expectativa, pero en una
     muestra corta (9 despachos con esta semilla) puede concentrar quantums consecutivos y
     demorar el primer turno de `T2` hasta el tick 16 (`total_resp = 25`).
3. **Costo y tiempo de retorno:**
   - **FCFS** obtiene el menor número de cambios de contexto (3) y el menor retorno total (42
     ticks), al no pagar interrupciones de quantum ni alargar `T0`.
   - **Round Robin** y **Lottery** triplican los despachos (9) y aumentan el retorno total (49 y
     58 ticks), mostrando el compromiso clásico entre baja latencia de respuesta y costo de
     preempción.

## Límites conocidos

- Una sola CPU en QEMU TCG; los tiempos absolutos en milisegundos tienen resolución de 10 ms
  (PIT a 100 Hz) y pueden variar ±1 tick por fase del primer tick respecto al arranque del timer.
- Las tareas del benchmark corren en modo kernel (espacio compartido), sin E/S bloqueante ni
  cambio de `CR3`.
- En el mecanismo actual todos los threads reciben `tickets = 1`; la asignación dinámica de pesos
  por proceso/thread queda fuera del alcance de B9.
- `Lottery` garantiza reproducibilidad para una misma semilla y misma secuencia de llamadas a
  `schedule()`, pero no promete equidad estricta en ventanas cortas.
