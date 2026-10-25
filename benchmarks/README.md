# Benchmarks

B4 añade la demo de corrección `scheduler/observation_demo.cpp`, ejecutada como variante
`observe` del kernel. Comprueba estados, despachos, bloqueo/despertar y páginas mediante
instantáneas públicas; no es una comparación de rendimiento entre políticas. Consultar
[el procedimiento](../docs/experiments/B4_OBSERVATION.md). Los demás experimentos siguen pendientes.

Las comparaciones de planificación pertenecen a `scheduler`, los experimentos de memoria a `memory` y los de contención a `synchronization`. Documentar los procedimientos en `docs/experiments`.

Cada experimento debe especificar carga, configuración de políticas o mecanismos, unidades de tiempo, semilla cuando corresponda, configuración del emulador y equipo, cantidad de muestras y límites de medición. Obtener datos mediante APIs públicas de observación, sin acceder a estructuras privadas.

La planificación podrá comparar espera, retorno, respuesta, cambios de contexto, reparto de CPU y equidad. La memoria podrá comparar fallos, reemplazos y uso de páginas. La sincronización debe explicar la semántica de mutex, semáforos o bloqueos de lectores/escritores antes de comparar contención y rendimiento.

Mantener código y datos de entrada reproducibles en Git. Las mediciones generadas necesitan una política documentada de almacenamiento. No inventar resultados ni tratar tipos de métricas sin implementación como datos medidos.
