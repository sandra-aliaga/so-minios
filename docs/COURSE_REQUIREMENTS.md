# Requisitos del curso y alcance de entrega

Resumen de la consigna proporcionada por el equipo. El objetivo es demostrar principios de sistemas operativos mediante un miniOS funcional, comprensible y ejecutable en QEMU desde Windows o Linux. No se exige un sistema comercial.

La entrega vence en la **segunda semana de diciembre de 2026**; el día exacto debe confirmarse con el curso. Adelantar trabajo durante octubre es una meta interna, no la fecha oficial. Las horas diarias disponibles todavía no se han concretado.

## Requisitos funcionales y evidencia mínima

| Requisito de la consigna | Implementación educativa mínima que debe concretarse | Evidencia de aceptación |
|---|---|---|
| Kernel y arranque | Kernel original, contrato BootInfo y ruta de arranque funcional | Inicio reproducible en QEMU; integración del loader propio según el alcance del equipo |
| Shell con comandos propios | Lectura de comandos y operaciones documentadas sobre servicios del OS | Comandos funcionan y muestran resultados reales; errores de comandos inválidos |
| Procesos y PCB | Descriptores, estados, recursos y ciclo de vida | Crear, ejecutar y terminar procesos; explicar PCB y transiciones |
| Planificación de CPU | Mecanismo correcto y política base Round Robin | Reparto de CPU observable y comparación reproducible con otra política si es viable |
| Threads y sincronización | Contextos de ejecución identificables y al menos una primitiva correctamente implementada | Explicar proceso frente a thread; demo de contención y exclusión mutua sin corrupción |
| Memoria y paginación | Asignación física, tablas propias, mapeos y permisos | Reservas respetadas, asignación/liberación y fallo de página controlado |
| E/S | Entrada y salida de consola mediante interfaces de dispositivos | Shell recibe entrada y muestra salida; manejo de errores y disponibilidad |
| Sistema de archivos virtual | VFS con implementación inicial RAMFS | Crear, escribir, leer y listar archivos según operaciones implementadas |
| Detección o gestión de deadlocks | Detección de ciclos en un escenario de recursos de instancia única; prevención como experimento adicional | Demo real reproducible con recursos de instancia única; explicar condiciones y límites |

Esta tabla propone evidencia verificable, no sustituye la aprobación del docente ni añade una exigencia de POSIX completo. La consigna no obliga explícitamente a ubicar la shell en espacio de usuario; el diseño del equipo sí lo contempla. Mantener ese diseño requiere ejecutar programas de usuario y definir una ABI mínima de llamadas al sistema. Un intérprete de comandos dentro del kernel puede servir de diagnóstico temporal, pero debe identificarse como tal.

Threads, sincronización y deadlocks son requisitos obligatorios del proyecto completo; no son extras descartables. Los experimentos adicionales de Lottery, reemplazo FIFO/CLOCK, memoria compartida, SMP, disco persistente o interfaces gráficas no aparecen como obligaciones específicas de la consigna y se priorizan después de la base funcional.

## Entregables

- Código fuente y repositorio Git con historial comprensible.
- Informe técnico: arquitectura, decisiones, módulos, errores, límites y resultados.
- Manual de instalación y uso con instrucciones probadas.
- Pruebas y experimentos reproducibles con datos reales.
- Presentación y demostración funcional.

La evaluación considera funcionalidad, comprensión de conceptos, implementación, experimentación y defensa técnica. Cada integrante debe poder explicar su parte y las interfaces con los demás.

## Organización

El [plan paralelo del OS](OS_WORK_PLAN.md) establece responsables, prerrequisitos, puntos de integración y calendario desde octubre hasta la entrega. Los [diagramas](architecture/diagrams.md) muestran comportamiento esperado; CURRENT_STATE.md registra lo que realmente existe. Ningún requisito se marca como cumplido solo porque tenga documentación o una declaración de API.
