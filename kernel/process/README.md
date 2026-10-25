# Procesos y threads

B5 separa PCB y ejecución: `ProcessId` y `ThreadId` son tipos distintos, sin conversión
implícita. Un proceso posee recursos y varios threads pueden compartirlos. El thread
posee estado planificable, contexto y pilas. Una CPU, capacidades fijas y sin heap.

## APIs públicas y propiedad

`process.hpp` publica creación de PCB kernel/usuario, snapshots y métricas de procesos,
préstamos `retain_process`/`release_process` y `terminate_process`. El PCB no tiene estado
Running: `ProcessSnapshot.thread_count` incluye todos sus threads vivos, también New;
`references` cuenta préstamos explícitos, separados de las referencias de threads.

`thread.hpp` publica creación lógica, New/Runnable/Running/Blocked, transiciones,
terminación, snapshots y candidatos. Los estados y `ThreadMetrics` corresponden a threads.
`create_thread(owner)` incrementa la referencia al PCB; `terminate_thread` la elimina.
IDs cero son inválidos, los contadores son monotónicos y el agotamiento del identificador
rechaza nuevas creaciones. No se reutiliza un ID. Máximo: 32 PCB y 32 threads globales.

`kernel_task.hpp` añade contexto y pila estática kernel de 16 KiB. `create_kernel_task`
recibe un propietario explícito. `create_user_thread` añade contexto de entrada CPL 3,
una pila de privilegios propia de 16 KiB y el rango de pila de usuario asignado por su PCB.
`kernel_context` y `user_context` prestan estado exclusivamente al coordinador; el préstamo
caduca al terminar el ThreadId. No hay PCB mutable expuesto al monitor.

## Memoria de usuario y liberación

`create_user_process` prepara un espacio inactivo mediante `memory::UserAddressSpace`.
Cada proceso tiene raíz propia, código RX, datos RW/NX y hasta ocho rangos de pila de
usuario de cuatro páginas. Los threads comparten esos mapeos, incluidas sus pilas de
usuario (no hay aislamiento entre threads). Tienen RSP, continuación y pila de privilegios
independientes. Los recursos físicos de todos los rangos quedan retenidos por el PCB
hasta destruir el proceso; terminar un thread no devuelve esas páginas a otro proceso.

Los rangos se reservan por adelantado al crear el PCB. Se asignan secuencialmente y no
se reutilizan hasta destruirlo; el perfil no crea threads durante una ejecución del runtime.
La capacidad de usuario indicada al crear la imagen limita las creaciones totales de esa
vida del PCB. No hay crecimiento dinámico, fork, loader ELF de usuario ni FPU/SIMD.

`terminate_process` devuelve Busy si quedan threads, préstamos o el espacio está activo.
No mata threads ni libera memoria compartida por sorpresa. El coordinador vuelve a su
propia pila y a la raíz supervisora antes de terminar el thread. Cuando no hay referencias,
el llamador destruye el PCB y devuelve las páginas y tablas propias; nunca libera las
tablas altas prestadas del kernel. La creación fallida revierte recursos antes de publicar
un ID utilizable. Los errores de entrada/capacidad/memoria no requieren pánico.

## Concurrencia y observación

Todas las operaciones requieren IF=0 y una CPU. Los llamadores de estado/recursos deben
cumplirlo; el runtime preserva IF en sus operaciones de tarea. No hay seguridad SMP.
`user_mapping` devuelve un mapeo por valor para observación de kernel; retener el proceso
mientras se use el recurso físico. El código de usuario no incluye estos headers.

## Validación

Las suites host comprueban ciclo de vida de threads, RR, contextos/pilas, recursos de PCB,
IDs incompatibles, memoria compartida y distinta entre procesos, referencias vivas,
espacio activo y reversión de todos los puntos de agotamiento de la creación de usuario.
La variante QEMU `threads` demuestra CPL 3, preempción, estado por thread, memoria
compartida y terminación local por fallo sin destruir al thread superviviente.
Consultar [B5_RUNBOOK.md](../../docs/kernel/B5_RUNBOOK.md) y ADR-012.
