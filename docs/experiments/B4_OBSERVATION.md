# B4: observación de ejecución reproducible

## Alcance y preparación

La variante `kernel_observe` ejecuta una carga cooperativa RR de dos tareas del kernel,
con espacio de direcciones compartido y una CPU. No es una shell ni un benchmark de
rendimiento. Usa J2 y la captura pública del monitor; no lee tablas privadas.

Desde la raíz, con las dependencias de SETUP.md y QEMU >= 9:

```sh
make format-check
make check
make smoke
```

`make smoke` construye y ejecuta también los otros once recorridos. El log original de
esta carga queda en `build/smoke/observe/serial.log` (o bajo `BUILD_DIR`). No versionar
logs, ELF, imágenes ni cifras dependientes del firmware. CI conserva los logs como
artefactos temporales. Anotar revisión de Git y versiones del compilador/QEMU/OVMF al
compartir una medición. La configuración común es q35/TCG, CPU qemu64, una CPU y 256 MiB.

Para repetir solo B4 después de construir, sin cambiar el runner:

```sh
python3 -c 'import runpy,sys; from pathlib import Path; sys.path.insert(0,"scripts"); runpy.run_path("scripts/smoke-qemu.py")["run_case"](Path("build").resolve(),"observe",30)'
```

Cada ejecución arranca una VM nueva: esto reinicia procesos, IDs, selección y memoria.
`initialize_runtime(false, 2)` reinicia los contadores de ejecución y el timer a 100 Hz;
no reinicia la tabla de procesos, selección acumulada ni memoria. La demo requiere un
arranque limpio y compara selección/páginas contra su baseline. El monitor nunca reinicia
contadores. No hay semilla aleatoria ni otro tráfico de tareas.

## Carga y puntos de captura

| Fase | Momento | Primera tarea | Segunda tarea |
|---|---|---|---|
| baseline | Runtime inicializado, antes de crear tareas/asignar una página | No existe | No existe |
| ready | Página asignada y dos tareas creadas | Runnable | Runnable |
| running | Primera entrada a la primera tarea | Running | Runnable |
| blocked | La primera se bloqueó; ejecuta la segunda | Blocked | Running |
| woken | La segunda despertó a la primera y cedió | Running | Runnable |
| sleeping | La primera pidió dormir dos ticks; reanuda la segunda | Blocked | Running |
| awake | La segunda terminó; idle despertó a la primera por deadline | Running | Terminada, sin fila |
| finished | Ambas terminaron, timer parado y página devuelta | No existe | No existe |

Las ocho copias se guardan en memoria estática durante la carga; se imprimen al terminar.
Cada captura mantiene IRQ suspendidas y conserva IF según el contrato del monitor. El
orden y los contadores de transiciones son deterministas. Los ticks absolutos y el número
de esperas idle pueden variar con la temporización del emulador: no exigir valores exactos
ni interpretarlos como tiempo de CPU. El recorrido espera hasta dos ticks desde la petición
de sueño; el periodo aproximado es 10 ms, pero no se mide duración de pared.

## Esquema y unidades

Cada grupo empieza con `MINIOS_SNAPSHOT phase=...` y sigue con páginas, estados,
ejecución y cero o más `MINIOS_TASK`. La fase y `tasks` delimitan el grupo; la salida
puede quedar parcial si falla el sink, por lo que un grupo incompleto no es una muestra válida.

| Registro/campo | Significado y unidad |
|---|---|
| SNAPSHOT ticks, frequency_hz, timer_running | Ticks entregados desde inicialización; frecuencia solicitada (PIT aproxima por divisor); flag 0/1 |
| SNAPSHOT tasks | Cantidad de IDs seleccionados, máximo 32; no es total de procesos |
| PAGES total/free/allocated/reclaimable | Páginas físicas de 4096 bytes; total administrado = free + allocated; reclaimable aún no recuperadas queda fuera del total |
| STATES runnable/running/blocked | Conteos globales de objetos en esos estados al capturar |
| STATES selections | `SchedulerMetrics.context_switches`: selecciones exitosas acumuladas, no todos los cambios de pila |
| STATES policy, scheduler_runnable | Valor de PolicyId (RoundRobin=1) y ejecutables observados por el planificador |
| EXECUTION dispatches | Entradas reales a tareas desde el coordinador |
| EXECUTION preemptions/yields/blocks/exits | Eventos del runtime desde su inicialización; blocks incluye sleep; exits cuenta retornos de tareas |
| EXECUTION idle_waits | Veces que el coordinador esperó IRQ; no duración ni número de tareas |
| TASK id/state | ID opaco y estado público de esa tarea; sin PCB mutable |

Los contadores de eventos son `uint64_t`, acumulativos y con desbordamiento modular sin
saturación. No comparar deltas de sesiones distintas ni asumir ausencia de wrap en
sesiones ilimitadas. La demo breve no se aproxima a ese límite. No se exportan latencias,
equidad, consumo de CPU ni fallos de página: no están instrumentados para esta carga.

## Oráculo y errores

La demo exige cinco despachos/selecciones adicionales, una cesión, dos bloqueos, dos
salidas, cero preempciones y al menos una espera idle. Los estados coinciden con la tabla;
al finalizar hay cero Runnable/Running/Blocked, el timer está parado y los IDs liberados
son inválidos. La página asignada reduce free en uno e incrementa allocated en uno;
al liberarla ambos valores vuelven al baseline. Los valores absolutos dependen de la imagen
y del firmware. El marcador final es:

```text
MINIOS_OBSERVE_OK tasks=2 snapshots=8 dispatches=5 block=ok wake=ok pages=ok errors=ok
```

Un ID ya terminado devuelve `InvalidProcess` y conserva la copia anterior. Un sink que
rechaza escribir devuelve `OutputFailed`; la demo continúa y emite las copias por COM1.
Si COM1 falla durante esa emisión, intenta un diagnóstico y se detiene sin pánico y sin
marcador de éxito. Un fallo de las invariantes del oráculo sí es un error de prueba.
La falta del marcador hace fallar el runner por timeout.

La suite host `monitor_snapshot` prueba errores de argumentos/IDs, IF previo conservado,
coherencia con procesos y memoria reales, bloqueo/despertar, ausencia de copias parciales,
formato de contadores de 64 bits, 32 filas y errores del sink. Modela IF y las fuentes de
timer/runtime sin ejecutar instrucciones privilegiadas; QEMU verifica la integración real.
Una prueba host no demuestra cambio físico de contexto.

## Evolución del esquema en B5

B5 conserva esta carga y su oráculo de transiciones, pero la unidad seleccionada es
ThreadId. MINIOS_PROCESSES añade PCB activos/threads vivos; MINIOS_TASK añade el ProcessId
propietario y MINIOS_STATES cuenta threads. La captura devuelve InvalidThread o
DuplicateThread, y RuntimeSnapshot añade user_faults. Consultar B5_RUNBOOK para el esquema
vigente. Los ejemplos anteriores documentan la base de B4 y no deben mezclarse con
mediciones de revisiones diferentes sin adaptar el consumidor.
