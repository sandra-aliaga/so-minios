# Monitor educativo

Fase 0: solo existe la base del repositorio. No hay implementación ejecutable.

## Propósito

Hacer observable el comportamiento de MiniOS para fines educativos.

## Responsabilidades

Observaciones comprensibles de solo lectura, solicitudes de control soportadas y futuros resultados de benchmarks durante la ejecución.

## Fuera de su alcance

Registro de depuración, propiedad de datos de subsistemas, acceso a colas privadas y análisis de comandos de la shell de usuario.

## API pública

No hay API de comandos. Los futuros comandos pertenecen a `src/commands`; los headers de métricas delimitan la observación de subsistemas.

## Dependencias

Instantáneas públicas y APIs de control de proceso, planificador, memoria, sincronización, llamadas, IPC, archivos e interbloqueos a medida que existan.

## Estado bajo su responsabilidad

Futuro registro de comandos y estado de presentación. Cada subsistema conserva su propio estado.

## Invariantes

Observar no modifica estructuras privadas. El control usa solicitudes soportadas, como elegir política. La shell usa la futura ABI de llamadas al sistema.

## Modelo de concurrencia

Las instantáneas necesitan coherencia documentada. No retener bloqueos privados al dar formato o solicitar control. Definir serialización, restricciones de IRQ, obligaciones del llamador y esperas.

## Métricas expuestas

Sin métricas propias todavía. Presentar instantáneas con unidades y límites de recopilación, sin inventar contadores.

## Comportamiento ante errores

Comandos desconocidos, controles no soportados e instantáneas no disponibles devuelven errores legibles. Un fallo de formato no justifica pánico.

## Cómo ampliar el módulo

Añadir comandos solo mediante APIs públicas de observación y control, con ejemplos reproducibles y sin punteros a PCB o colas.

## Trabajo futuro

Vistas ps/pcb/mem/scheduler, trazas, bloqueos, IPC, interbloqueos y presentación de benchmarks.

## Trabajo en paralelo y vista visual

Consultar el [plan del OS](../../docs/OS_WORK_PLAN.md) para responsabilidades y prerrequisitos, y los [diagramas de comportamiento](../../docs/architecture/diagrams.md) para observación y controles (apartado 6). Son recorridos esperados, no funcionalidad implementada.
