# Experimentos de interbloqueo

Fase 0: solo existe la base del repositorio. No hay implementación ejecutable.

## Propósito

Preparar experimentos de interbloqueo en MiniOS.

## Responsabilidades

Grafos de recursos y espera, detección o prevención, estadísticas y demostraciones reproducibles.

## Fuera de su alcance

Propiedad de primitivas de sincronización, políticas de planificación o recuperación automática arbitraria.

## API pública

No hay API pública. Las futuras observaciones y solicitudes de control pertenecen a `include/minios/deadlock`.

## Dependencias

Futuras APIs públicas de observación de procesos y sincronización. No inspeccionar colas privadas.

## Estado bajo su responsabilidad

Futuras instantáneas del grafo, resultados de detección y metadatos de experimentos.

## Invariantes

Distinguir una instantánea coherente de datos incompletos. Las demostraciones intencionales deben estar identificadas y ser reproducibles.

## Modelo de concurrencia

Definir sincronización de instantáneas sin crear ciclos de bloqueos; documentar IRQ, obligaciones del llamador y si la detección puede esperar.

## Métricas expuestas

Ninguna todavía. Las futuras instantáneas podrán mostrar ciclos, tareas afectadas y costo de detección.

## Comportamiento ante errores

Datos incompletos o recursos no disponibles requieren diagnósticos explícitos. La detección no debe terminar procesos silenciosamente.

## Cómo ampliar el módulo

Empezar con lógica pura de detección de ciclos y pruebas deterministas. Diseñar puntos de observación con los módulos responsables.

## Trabajo futuro

Modelo de grafo, detección de ciclos, demostración de prevención e integración con el monitor.

## Trabajo en paralelo y vista visual

Consultar el [plan del OS](../../docs/OS_WORK_PLAN.md) para responsabilidades y prerrequisitos, y los [diagramas de comportamiento](../../docs/architecture/diagrams.md) para grafo de espera y límites del ejemplo (apartado 9). Son recorridos esperados, no funcionalidad implementada.
