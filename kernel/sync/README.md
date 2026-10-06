# Sincronización

Fase 0: solo existe la base del repositorio. No hay implementación ejecutable.

## Propósito

Preparar las primitivas de sincronización de MiniOS.

## Responsabilidades

Mutex para propiedad exclusiva, semáforos para permisos contados o señalización y bloqueos de lectores/escritores para lecturas concurrentes con escritura exclusiva.

## Fuera de su alcance

Política de planificación, propiedad de la tabla de procesos o presentar estas primitivas como algoritmos intercambiables.

## API pública

`include/minios/sync/metrics.hpp` define `SyncMetrics`. Las operaciones de las primitivas aún no están especificadas.

## Dependencias

Futuras interfaces públicas de bloqueo y despertar de procesos, y operaciones atómicas de arquitectura cuando sean necesarias.

## Estado bajo su responsabilidad

Futura propiedad de primitivas, permisos, colas de espera y contadores de contención.

## Invariantes

Propiedad exclusiva del mutex; permisos del semáforo no negativos; los escritores activos excluyen lectores y otros escritores.

## Modelo de concurrencia

Cada primitiva debe documentar bloqueo interno, reglas de propiedad, orden de bloqueos, uso desde IRQ, obligaciones del llamador y posibilidad de espera. La equidad entre lectores y escritores está pendiente.

## Métricas expuestas

`SyncMetrics` declara `acquisitions`, `contentions` y `blocked_count`. Las estadísticas de lectores/escritores y tiempos de espera son futuras. No se recopilan contadores.

## Comportamiento ante errores

El uso inválido necesita resultados documentados o comprobaciones de invariantes; la falta de recursos es recuperable. Definir contratos antes de añadir cancelación o tiempos límite.

## Cómo ampliar el módulo

Implementar una primitiva a la vez, con invariantes y pruebas de contención controlada. Exportar instantáneas sin exponer colas de espera.

## Trabajo futuro

Mutex, semáforo, bloqueo de lectores/escritores, reglas de equidad y cargas reproducibles de contención.

## Trabajo en paralelo y vista visual

Consultar el [plan del OS](../../docs/OS_WORK_PLAN.md) para responsabilidades y prerrequisitos, y los [diagramas de comportamiento](../../docs/architecture/diagrams.md) para recursos compartidos y espera (apartados 7 y 9). Son recorridos esperados, no funcionalidad implementada.
