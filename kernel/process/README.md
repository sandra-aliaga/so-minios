# Gestión de procesos

Fase 0: solo existe la base del repositorio. No hay implementación ejecutable.

## Propósito

Gestionar los procesos del kernel monolítico modular de MiniOS.

## Responsabilidades

Identificadores, descriptores, estados y transiciones, ciclo de vida, bloqueo y despertar, y estadísticas de procesos.

## Fuera de su alcance

Elegir la política de planificación, ejecutar instrucciones de cambio de contexto o dar formato a la salida de la shell.

## API pública

`include/minios/process/process.hpp` define `ProcessId` y `ProcessState`. `ProcessMetrics` y `get_metrics()` declaran observación; las APIs de ciclo de vida y todas las implementaciones están pendientes.

## Dependencias

Futuras interfaces públicas de memoria y contexto de arquitectura. El planificador consume vistas de procesos ejecutables sin ser dueño de su estado.

## Estado bajo su responsabilidad

Futura tabla de procesos, estados, relaciones padre/hijo y datos estadísticos.

## Invariantes

Cada proceso en ejecución pertenece a una sola CPU. Un proceso bloqueado no puede figurar como ejecutable. Solo este módulo modifica el ciclo de vida.

## Modelo de concurrencia

Antes de implementar, definir protección de la tabla, orden de bloqueos con el planificador, requisitos de IRQ y operaciones que pueden esperar.

## Métricas expuestas

Sin implementación. Las futuras instantáneas `ProcessMetrics` mostrarán estado y estadísticas sin exponer el PCB.

## Comportamiento ante errores

Identificadores inválidos y falta de recursos requieren resultados recuperables. Un estado contradictorio viola una invariante.

## Cómo ampliar el módulo

Añadir operaciones con transiciones documentadas e instantáneas de solo lectura. Coordinar explícitamente los cambios de frontera con el planificador.

## Trabajo futuro

Diseño del PCB, creación y terminación, bloqueo y despertar, metadatos de contexto y observación.

## Trabajo en paralelo y vista visual

Consultar el [plan del OS](../../docs/OS_WORK_PLAN.md) para responsabilidades y prerrequisitos, y los [diagramas de comportamiento](../../docs/architecture/diagrams.md) para estados y relación PCB/threads (apartados 3 y 7). Son recorridos esperados, no funcionalidad implementada.
