# J2: Tareas reales, Round Robin y preempción

## Reproducción

Desde la raíz con los requisitos de [SETUP.md](../SETUP.md):

```sh
make format-check
make check
make test
make lint
```

`make check` ejecuta siete suites host. La nueva suite `kernel_task` cubre argumentos
inválidos, agotamiento de las 32 ranuras, rechazo de liberación de una tarea con contexto
en Running, invalidación de préstamos, reutilización con ID nuevo y canarios iniciales.
Las suites B2/B3 previas conservan la comprobación de estados y selección RR.

`make test` comprueba ELF y diez recorridos QEMU: los ocho anteriores y las variantes
`cooperative` y `preemptive`. Se ejecutan en ese orden para probar cooperación antes
de IRQ. Los logs reales están en `build/smoke/<variante>/serial.log`.

## Cooperación, bloqueo y ausencia de candidatos

Las dos tareas alternan cuatro rondas mediante `yield_current`, comprobando el orden,
una variable local y el único estado Running. La primera se bloquea; la segunda
comprueba Blocked y la despierta. La primera duerme dos ticks y la segunda termina.
El dispatcher queda sin ejecutables, espera una IRQ en idle y reanuda la durmiente.
Ambas terminan y se invalidan sus IDs/contextos. También se prueba una ejecución
inicial sin tareas, que retorna sin despachos y permite reinicializar el runtime.

```text
MINIOS_SCHED_COOP_OK tasks=2 turns=8 block=ok wake=ok idle=ok exited=2
MINIOS_RUNTIME dispatches=13 preemptions=0 idle_waits=2
```

El número de esperas idle es una observación local; la aceptación exige al menos una,
no un valor exacto. El marcador principal se emite después de comprobar los estados,
los canarios y la correspondencia entre selecciones RR y despachos físicos.

## Preempción de una tarea sin cesión

La primera tarea mantiene un bucle Assembly sin `yield` ni `hlt`, con patrones en los
15 registros generales (RDI conserva el puntero de la bandera). Solo la segunda tarea
puede detener ese bucle. Para llegar a ella, el PIT debe agotar un quantum de dos ticks
y el hook posterior al EOI debe suspender correctamente a la primera.

La segunda comprueba que hubo preempción, duerme tres ticks y, al reanudarse, escribe
la bandera. La primera verifica los registros; el bucle también comprueba CF alrededor
de `pause`. Las dos regresan por el trampolín y terminan en la pila del dispatcher.
El código C++ también comprueba Running único y canarios.

```text
MINIOS_PREEMPT_OK tasks=2 no_yield=1 registers=ok states=ok exited=2
MINIOS_RUNTIME dispatches=7 preemptions=4 idle_waits=0
```

Los contadores de esta ejecución son observaciones, no tiempos garantizados; se exige
al menos dos preempciones y dos terminaciones. Desactivar el quantum deja al primer
trabajador esperando indefinidamente la bandera y no puede producir el marcador.

## Perfil y límites

Validación local con GCC 16.2.1, QEMU 11.1.2, OVMF, q35/TCG, qemu64, una CPU y 256 MiB.
Las pilas de 16 KiB pertenecen a process y permanecen en memoria Kernel; tienen canarios,
sin guardas ni aislamiento. La pila del dispatcher es la pila propia de J1. Las tareas
se crean antes de `run_tasks`; no hay spawn durante la ejecución ni procesos de usuario.
Consultar [ADR-009](../decisions/ADR-009-preemptive-runtime.md) para contratos de IF,
retorno de IRQ, propiedad y métricas. El kernel normal conserva la demo PIT de A2;
las variantes de integración ejecutan el runtime.

Al enlazar por primera vez B3 se detectó un selector nulo: su inicialización global
llamaba a una función y dependía de constructores que el arranque no ejecuta. RR ahora
se obtiene explícitamente; `linker.ld` rechaza `.init_array` no vacía. Las pruebas host
por sí solas no detectaban esta diferencia del entorno freestanding.
