# Sincronización

B7 implementa mutex de espera no recursivo: propietario ThreadId, FIFO acotada y
suspensión real mediante la API pública del coordinador. No posee estados de procesos
ni decide políticas. Process no importa sync; scheduler no lee sus colas.

lock_mutex exige tarea actual Running e IF=1; retorna éxito solo con propiedad.
try_lock_mutex no espera y admite IF=0. Unlock entrega el mutex al primer waiter y lo
despierta; destroy rechaza mutex ocupado. Las tablas y snapshots conservan IF en una CPU.
No usar desde IRQ, retener bloqueos IRQ al esperar ni terminar con mutex poseído.
Adquirir varios en un orden global; sin recursión, timeout, cancelación general ni SMP.

La variante QEMU sync comprueba tres tareas reales, exclusión con cesión, FIFO, doce
incrementos, bloqueos, despertar y recuperación. Host comprueba protocolo y errores.
Ver [ADR-017](../../docs/decisions/ADR-017-blocking-mutex.md) y
[B7_RUNBOOK.md](../../docs/kernel/B7_RUNBOOK.md). Semáforos/RW locks siguen fuera de alcance.

B8 añade `include/minios/sync/wait_snapshot.hpp`: `get_wait_edges` copia con IF=0 los
arcos `{waiter, holder, resource}` de las colas reales y devuelve `{written, total}` para
que el consumidor detecte instantáneas incompletas. No expone las colas internas; la usa
`kernel/deadlock`.
