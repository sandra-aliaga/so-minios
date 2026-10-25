# Monitor educativo

B4 implementa captura y presentación de ejecución del kernel. No hay parser de comandos
ni shell de usuario. Los subsistemas conservan la propiedad de sus datos y recursos.

## API pública

`include/minios/monitor/snapshot.hpp` define `ExecutionSnapshot`, `capture` y `emit`.
La captura usa únicamente APIs públicas de procesos, planificador, runtime, timer y
asignador físico; no devuelve referencias a PCB, pilas, colas ni tablas de páginas.

El llamador indica hasta 32 ThreadId distintos aún vivos. Esta selección no es una enumeración
de todos los procesos: los agregados de threads incluyen los estados del sistema completo y las
filas incluyen solo los IDs solicitados. Cero IDs permite observar solo agregados.

## Coherencia y concurrencia

Capturar después de inicializar memoria e IRQ, en una CPU. `capture` deshabilita IRQ,
copia todos los valores y restaura el IF previo, también ante IDs inválidos o duplicados.
Las fuentes actuales solo se modifican en esta CPU; NMI no debe escribirlas. La captura
es coherente durante ese intervalo, pero queda histórica al restaurar IF. No proporciona
seguridad SMP. La búsqueda es acotada por 32 IDs y la tabla pública de capacidad fija.
No asigna memoria, imprime, espera ni retiene bloqueos privados.

El llamador conserva válidos los buffers y no comparte la salida con otro escritor.
En error `output` queda intacto; los IDs terminados dan `InvalidProcess`. No reintentar
indefinidamente: descartar el ID o recopilar solo agregados. La captura no reinicia nada.

## Presentación y errores

`emit` consume una copia por referencia constante y un `OutputSink`; no consulta estado
vivo. El callback consume la cadena temporal antes de retornar y no la retiene. El llamador
serializa el dispositivo y emite después de la captura. Una fase inválida, callback nulo,
exceso de filas o estado desconocido devuelve `InvalidArgument` antes de emitir. El
formato usa buffers fijos de 384 bytes por línea y no asigna memoria. `OutputFailed`
detiene la emisión; puede haber líneas anteriores completas o una línea parcial. No hay
pánico ni reintento automático. `serial::try_write` permite propagar el fallo COM1.

Consultar [B4_OBSERVATION.md](../../docs/experiments/B4_OBSERVATION.md) para el esquema,
unidades, reinicio y demo de bloqueo/despertar. La salida serial de la demo se realiza
con IF=0 después de terminar las tareas; no mide coste de impresión ni seguridad de
escrituras concurrentes desde tareas preemptivas.

## Límites y ampliación

No se observan métricas todavía declarativas de sincronización, syscalls, IPC ni deadlocks.
No se interpreta `page_faults` como medición de fallos reales. El monitor no controla estados
ni políticas; los futuros controles deben pasar por sus APIs responsables. Un consumidor
de usuario necesitará B6 y reglas de copia/autorización; no puede incluir headers del kernel.

## Esquema B5

La selección usa ThreadId y las filas incluyen su ProcessId propietario. `threads` contiene
estados planificables; `processes` cuenta PCB activos y sus threads vivos, incluidos New.
La presentación añade MINIOS_PROCESSES y el campo process en MINIOS_TASK; MINIOS_STATES
cuenta threads. `user_faults` es un evento del runtime, distinto de page_faults. El esquema
B4 anterior a B5 no debe mezclarse con este sin revisar unidades/campos. La capacidad de
filas sigue siendo 32; no hay enumeración privada de PCB ni pérdida de coherencia IF.
