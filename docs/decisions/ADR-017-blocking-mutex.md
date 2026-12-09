# ADR-017: mutex de espera y coordinador de tareas

## Estado

Corrección B7 para revisión. Conserva MutexId/ThreadId y los métodos existentes; añade
try_lock_mutex y errores explícitos. La espera se conecta al coordinador público de
ADR-009, sin que process dependa de sync ni scheduler importe las colas privadas.

## Contrato

Una CPU, mutex no recursivo con propietario y cola FIFO acotada. El caller debe existir,
ser la tarea actual y estar Running. lock_mutex requiere IF=1, no admite contexto IRQ
y retorna None solo cuando el thread posee el mutex. try_lock_mutex no suspende y puede
usarse con IF=0; retorna WouldBlock sin encolar. Unlock exige propietario actual.

Las tablas/colas/métricas se protegen conservando IF. La publicación de la espera y la
suspensión ocurren con IF=0. block_current conserva la pila/contexto; el coordinador
cambia Running a Blocked después de abandonar la pila de la tarea. Unlock transfiere
propiedad FIFO y despierta mediante wake_task. Al reanudar se revalida la propiedad;
un despertar ajeno no permite atravesar la sección crítica. No hay espera activa.

Destroy rechaza propietario o waiters con Busy. La recursión retorna Deadlock. IDs y
estados inválidos no modifican propiedad/colas. Un thread debe liberar sus mutex antes
de terminar; no existe liberación forzada, cancelación general ni herencia de prioridad.
Un waiter terminado externamente se descarta al liberar; un waiter ya Runnable por un
despertar externo recibe la transferencia sin una segunda transición inválida.

No retener bloqueos IRQ mientras se espera. Un mutex de espera puede seguir poseído al
ceder voluntariamente, como muestra la demo; adquirir varios exige un orden global para
prevenir ciclos. B8 demuestra intencionalmente el orden opuesto. No afirmar soporte SMP.

## Evidencia

Host valida identidad/contexto, errores, propiedad, destrucción y un backend de suspensión
controlado. La variante sync ejecuta tres contextos reales, doce incrementos protegidos,
cesión dentro de la sección crítica, cola FIFO, bloqueo/despertar y salida limpia. Sus
métricas provienen de operaciones y del runtime, no de llamadas secuenciales a cuerpos.
