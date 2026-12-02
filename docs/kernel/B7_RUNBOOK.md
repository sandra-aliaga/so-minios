# B7: exclusión y espera real

make test incluye trece suites host y dieciséis variantes QEMU. La variante sync ejecuta
tres tareas, cuatro incrementos por tarea y cesión dentro del mutex. Comprueba que nadie
modifique el contador mientras el propietario está suspendido, orden 0/1/2 repetido,
contador 12, tres salidas, bloqueos reales, waiters drenados y mutex destruido.

```text
MINIOS_SYNC_OK tasks=3 counter=12 fifo=ok block=real wake=ok ownership=ok reclaimed=ok
```

El log original está en build/smoke/sync/serial.log. make check comprueba el protocolo
con un backend host controlado; no acredita por sí solo cambio físico de contexto.
Leer ADR-017 y mutex.hpp: lock requiere IF=1 y tarea actual Running; try_lock no espera
y admite IF=0. InvalidThread/InvalidContext, NotOwner, Deadlock, WouldBlock, Busy y
WaiterQueueFull son errores recuperables; ninguna adquisición fallida concede propiedad.

Mutex sin recursión, una CPU, capacidades 16 mutex y ocho waiters cada uno. No llamar
lock desde IRQ ni terminar mientras se poseen mutex. No hay cancelación general, timeout,
herencia de prioridad ni SMP. Las secciones internas conservan IF; los datos del cliente
se protegen con la propiedad. Snapshot/métricas no exponen tablas privadas. La contención
cuenta intentos ocupados válidos y blocked_count cuenta waiters pendientes.

La corrección no acepta automáticamente B8 ni A6. A6 puede usar try_lock en su perfil
no bloqueante IF=0 cuando se coordine su integración; no bloquear dentro de handlers sin
revisar conjuntamente su contrato. J3 conserva su reproducción humana pendiente.
