# Experimentos educativos

La [demo B4 de observación](B4_OBSERVATION.md) comprueba corrección con dos tareas del
kernel y ocho instantáneas. No hay comparaciones de rendimiento todavía. Las cargas
pertenecen a `benchmarks/` y las demos de usuario a `user/programs/demos/`. Registrar
procedimientos y resultados solo cuando puedan reproducirse.

| Área | Comparación futura | Mediciones |
|---|---|---|
| Planificación | FCFS, Round Robin, Lottery | Espera, retorno, respuesta, cambios de contexto, reparto de CPU, equidad |
| Sincronización | Mutex, semáforo y bloqueo de lectores/escritores en escenarios adecuados | Contención, tiempo y tareas bloqueadas, rendimiento, comportamiento de lectores/escritores |
| Memoria | FIFO, CLOCK / Second Chance | Fallos de página, reemplazos, uso de páginas físicas |
| Interbloqueos | Ciclo intencional, detección y regla de prevención | Relaciones de espera, ciclos detectados, resultado |

Un mutex ofrece propiedad exclusiva, un semáforo cuenta disponibilidad de recursos o señaliza eventos, y un bloqueo de lectores/escritores permite lectores concurrentes con escritura exclusiva. Satisfacen necesidades diferentes; compararlos solo donde coincidan las condiciones de corrección de la carga.

Cada informe debe indicar revisión, configuración de compilación, entorno QEMU/equipo, entradas, cantidad de tareas, duraciones y unidades, parámetros de políticas, semilla aleatoria si corresponde, preparación y reinicio, repeticiones, ubicación de datos originales y limitaciones. Separar corrección y rendimiento. Reiniciar contadores y estado entre ejecuciones, mantener constantes los demás datos de entrada y explicar la coherencia de tiempos y contadores antes de extraer conclusiones.

Obtener mediciones mediante instantáneas de APIs públicas. Un benchmark no accede a colas, tablas de páginas ni estructuras de bloqueos privadas. No inventar tiempos ni deducir éxito de ejecución a partir de comprobaciones de compilación.
