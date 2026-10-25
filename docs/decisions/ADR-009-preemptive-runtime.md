# ADR-009: Coordinación de tareas y retorno de IRQ

## Estado

Aceptado e integrado mediante PR #31; aceptación verificada el 2026-10-22 para J2 / issue #9.
Concreta la integración prevista por
ADR-008 sin cambiar BootInfo ni convertir el contexto cooperativo en frame de IRQ.

## Propiedad y dependencias

`process` posee los descriptores, metadatos de entrada, contextos y pilas estáticas de
16 KiB. Su capacidad sigue siendo 32 tareas; no hay heap, aislamiento de usuario ni
páginas de guarda en estas pilas. Los canarios detectan alteraciones de los extremos.
`create_kernel_task` valida callbacks, reserva una ranura New y prepara el contexto
antes de devolver un ID. Si falla, revierte la ranura. El coordinador publica Runnable
solo después del éxito. No se ejecutan constructores globales; el linker rechaza una
`.init_array` no vacía y RR obtiene su descriptor por una llamada explícita. Las tablas
de descriptores y la demo A3 usan inicialización por valor para evitar constructores
dinámicos incluso cuando su resultado coincidiría con la BSS a cero.

`kernel_context` presta exclusivamente el contexto al coordinador, nunca un PCB.
El préstamo termina al liberar el ID. Una tarea con contexto en Running no puede
terminarse mediante `terminate_process`; los descriptores solo lógicos conservan la
compatibilidad de B2. La salida pasa por el dispatcher, que ya en su propia pila
cambia el estado y libera la ranura. `process` no importa scheduler.

`runtime.cpp` coordina transiciones públicas y llama a `schedule`; la política RR
sigue siendo pura. Core instala la demo y consume APIs públicas. Todas las operaciones
sobre estados, candidatos y recursos se serializan con IF=0 en una CPU. No habilitar
IRQ ni ceder con bloqueos adquiridos. Las primitivas de sincronización pertenecen a B7.
Las APIs de bajo nivel de B2/B3 no se vuelven automáticamente seguras con IF=1.

## Cooperación y terminación

`create_task` prepara una entrada que habilita IRQ antes de ejecutar el callback.
El trampolín de A3 llama a la salida del coordinador cuando la entrada retorna.
`yield_current`, `block_current` y `sleep_for` deshabilitan IRQ, guardan la continuación
y vuelven al dispatcher sin cambiar estados desde la pila que se abandona. El dispatcher
aplica Yield, Block o Exit antes de seleccionar; nunca llama a `schedule` con Running
previo. La reanudación cooperativa restaura el IF que tenía esa misma operación.

`run_tasks` exige IF=0, inicialización válida y una pila propia del coordinador. Todas
sus tareas se crean mediante `create_task` antes de comenzar; la creación durante la
ejecución se rechaza. No mezclar descriptores lógicos externos con este runtime.
Al terminar todos los candidatos y bloqueados, desconecta hook y PIT y retorna con
IF=0. Se permite inicializar otra ejecución; los IDs continúan siendo monotónicos.

## Preempción al retorno de IRQ

El callback PIT conserva su contrato: solo entrega el tick y actualiza el quantum,
sin esperar, imprimir, asignar ni cambiar de pila. Frecuencia solicitada 100 Hz y
quantum configurable en ticks; la demo usa dos ticks, aproximadamente 20 ms.

`irq.S` guarda los 15 registros generales y el frame largo RIP/CS/RFLAGS/RSP/SS.
`IrqFrame` publica el layout y sus aserciones. Después de `irq_dispatch` y del EOI,
la entrada Assembly llama al hook explícito de retorno, todavía con IF=0 y DF=0.
Si expiró el quantum y se interrumpió una tarea con IF=1, el hook usa
`switch_irq_context` para guardar su continuación y volver al dispatcher.

Este puente comparte la secuencia de guardado cooperativo, pero mantiene el frame
IRQ completo vivo debajo de la continuación, en la pila de la tarea. Al despachar
esa tarea otra vez, retorna el hook y Assembly restaura todos los registros y ejecuta
`iretq`, incluido el IF original. No se hace cast entre frames, no se descarta el frame
interrumpido y no se habilita IRQ dentro del hook. Las IRQ quedan deshabilitadas durante
el cambio y las transiciones; no hay anidamiento IRQ en esa sección. NMI y doble fallo
mantienen la política fatal e IST independientes de A2.

El puente se usa exclusivamente en esta frontera posterior al EOI. `switch_context`
continúa prohibido en callbacks ordinarios de IRQ. IF=0 difiere la preempción hasta
restaurarlo; no hay preempción segura de futuros bloqueos solo por añadir el timer.

## Despertar e idle

El runtime mantiene plazos de espera, no estados privados de procesos. El dispatcher
transforma Blocked en Runnable mediante `make_runnable` cuando vence un plazo.
El despertar se atiende en la siguiente visita al dispatcher; el plazo no promete
latencia exacta. `wake_task` permite despertar explícitamente y cancela el plazo previo.
La suma que desbordaría el contador de ticks se rechaza sin bloquear la tarea.

Sin candidatos y con bloqueados, el dispatcher ejecuta `sti; hlt; cli`, con IF=0 antes
de decidir reposar. El PIT lo despierta y se revisan los plazos de nuevo; no hay ventana
entre habilitar IRQ y entrar en reposo. Sin candidatos ni bloqueados, retorna sin
restaurar un contexto nulo. Una espera indefinida sin productor continúa bloqueada;
no se inventa un ProcessId de idle ni un mecanismo de detección de deadlock.

## Métricas y evidencia

`SchedulerMetrics.context_switches` conserva su significado de selecciones exitosas.
`RuntimeSnapshot.dispatches` cuenta transferencias dispatcher → tarea, incluidas
reanudaciones de la misma tarea. `preemptions` cuenta suspensiones por quantum;
`yields`, `blocks`, `exits` e `idle_waits` cuentan sus eventos. No representan tiempos
civiles ni todas las transferencias de pila en ambos sentidos. Las instantáneas de
runtime conservan IF al copiarse; las de B2/B3 requieren IF=0.

La demo verifica que el incremento de selecciones coincida con los despachos y que
no queden estados ejecutables ni contextos accesibles al terminar. Consultar
[J2_RUNBOOK.md](../boot/J2_RUNBOOK.md) para comandos y evidencia. Una CPU y tareas de
kernel no acreditan SMP, threads de usuario, aislamiento, FPU/SIMD ni loader propio.

## Evolución B5

ADR-012 separa PCB y ThreadId planificable; las referencias a ProcessId como unidad de
J2 describen el modelo histórico. El runtime actual selecciona threads, conserva el mismo
protocolo de retorno IRQ y cambia raíz/contexto de usuario mediante arquitectura. Vuelve
al supervisor antes de terminar el thread. El PCB conserva recursos mientras haya otros
threads o préstamos. El perfil de kernel J2 conserva sus demos de regresión.
