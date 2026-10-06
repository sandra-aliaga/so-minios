# Plan paralelo para los dos integrantes del OS

Este plan parte del estado real: existe la base del repositorio y el contrato, pero todavía no arranca un kernel. La entrega del curso vence en la **segunda semana de diciembre de 2026**; falta confirmar el día exacto y las horas diarias disponibles. Los nueve requisitos están registrados en [COURSE_REQUIREMENTS.md](COURSE_REQUIREMENTS.md). Se usan **siete jornadas relativas** para aprovechar el trabajo concentrado de esta semana, no como promesa de terminar todo el proyecto antes de que se reduzca la disponibilidad de herramientas de asistencia.

La división puede comenzar de inmediato: **OS-A construye la plataforma; OS-B construye la lógica de memoria y ejecución**. Los nombres son roles temporales, no nombres de personas ni módulos nuevos. Cada integrante trabaja en su clon y rama; ambos integran diariamente una parte comprobada.

## 1. Qué intentar terminar esta semana

Hay dos hitos distintos:

| Hito | Resultado comprobable | Prioridad |
|---|---|---|
| Base del kernel | Arranque con Limine en UEFI, BootInfo validado, salida serie, excepciones tempranas, asignador físico y tablas/pila propias | Obligatorio para avanzar; primer objetivo de la semana |
| Ejecución mínima | Dos tareas del kernel con pilas separadas, cambio de contexto y Round Robin; después, preempción por timer y métricas | Objetivo adicional de la semana si la base anterior funciona |

Empezar con cambio cooperativo permite comprobar pilas y contextos antes de combinarlo con interrupciones. Una demo cooperativa no acredita preempción. Las tareas del kernel no acreditan procesos aislados de usuario.

El proyecto completo exige las nueve áreas de la consigna, incluidos threads, sincronización, VFS y deadlocks. El diseño elegido añade espacio de usuario y llamadas al sistema como prerrequisitos de la shell. **Desde la fase 0 no hay evidencia para prometer que todo termine en una semana con dos integrantes.** Esta semana se adelanta la base de mayor riesgo; el calendario hasta diciembre reserva implementación, experimentos y defensa. IPC y políticas adicionales se añaden cuando apoyen el aprendizaje y no desplacen requisitos obligatorios.

## 2. División principal

| Área | OS-A: plataforma e integración | OS-B: memoria y ejecución |
|---|---|---|
| Compilación y arranque | Toolchain, CMake/Make, linker, imagen, QEMU, adaptador Limine, `_start` y coordinación de `kernel_entry` | Revisa contrato y aporta inicializadores públicos de sus módulos |
| Diagnóstico | COM1, logging, panic y salida mínima de excepciones | Pruebas de lógica y mediciones verificables |
| Arquitectura | CPU, GDT/IDT, stubs de excepciones/IRQ, timer y cambio de contexto Assembly | Usa esas APIs sin instrucciones de CPU ni registros propios |
| Memoria | Operaciones específicas de paginación x86-64 y activación de tablas/pila | Asignador físico, reservas, memoria virtual genérica y métricas |
| Ejecución | Guardado/restauración de contexto y entrega de ticks mediante interfaz | Tabla y estados de tareas, mecanismo del planificador, Round Robin |
| Demostración | Entorno QEMU reproducible y fallos controlados | Cargas simples, instantáneas y resumen de resultados |
| Integración | Coordina inicialización y archivos centrales | Coordina estado de procesos y selección; revisa la inicialización |

OS-A mantiene `kernel/arch/x86_64/`, `kernel/core/`, `kernel/debug/`, `kernel/drivers/`, scripts de imagen/QEMU, linker y configuración de compilación. OS-B mantiene `kernel/memory/`, `kernel/process/`, `kernel/scheduler/`, demos de ejecución y futuras observaciones mínimas de `kernel/monitor/`.

Los dos integrantes del bootloader mantienen `boot/custom/`. OS-A se encarga del adaptador de desarrollo para que el OS no espere al loader propio. `shared/include/minios/boot/` se modifica solo coordinando ambos equipos. La división puede cambiar por experiencia personal, pero debe quedar explícita antes de editar.

## Preparación del entorno de cada integrante

Seguir [SETUP.md](SETUP.md) para instalación en Ubuntu, Arch o Windows/WSL2, herramientas de desarrollo, QEMU/OVMF y hooks. Cada integrante debe poder ejecutar las comprobaciones de su clon. A1 concreta las dependencias de arranque todavía pendientes y actualiza esa guía con versiones y pasos realmente probados.

## 3. Primer acuerdo conjunto: 45 a 60 minutos

Leer ambos contratos de arranque y ADR-004. Acordar las interfaces siguientes antes de generar implementaciones dependientes. Excepto BootInfo y las declaraciones ya existentes, esta tabla describe **requisitos pendientes**, no APIs nuevas aprobadas ni implementadas.

| Frontera | Responsable | Qué debe acordarse | Qué permite avanzar en paralelo |
|---|---|---|---|
| BootInfo v1 | Ambos equipos; OS-A integra | Cumplir 128 bytes, HHDM y reserva de imagen sin cambiar el ABI | OS-B puede probar normalización y reservas con mapas sintéticos |
| Asignación física | OS-B | Resultado de una página física, falta de memoria, liberación y reservas iniciales | OS-A puede consumir páginas sin conocer la lista o bitmap privado |
| Paginación de arquitectura | OS-A, revisada por OS-B | Crear/activar tablas, mapear páginas y comunicar errores; separar operaciones genéricas y registros x86-64 | OS-B desarrolla mapeos usando un contrato claro |
| Contexto de ejecución | OS-A | Tipo público acotado u objeto opaco, pila, entrada de tarea y restricciones del cambio | OS-B prepara descriptores y ciclo de vida sin diseñar registros |
| Timer | OS-A | Eventos de ticks, unidad temporal e instalación del receptor desde inicialización | OS-B recibe eventos sin conocer PIT/APIC ni headers privados |
| Estados y replanificación | OS-B, revisada por OS-A | Transiciones públicas, cesión, bloqueo/despertar, idle y protocolo frente a IRQ | OS-A sabe cómo entregar eventos; process no importa scheduler |
| Proceso frente a thread | OS-B, revisada por OS-A | PCB como dueño de recursos; contexto y estado de cada thread; identificador de la unidad planificable | Evita equiparar dos tareas del kernel con dos procesos aislados |
| Observación | Dueño de cada módulo | Instantáneas por valor, unidades, coherencia y disponibilidad tras inicialización | Las demos leen APIs, no tablas privadas |

Acordar dónde se permite esperar, cuándo deben desactivarse interrupciones y qué estado protege cada sección crítica. Una sola CPU no elimina las carreras con IRQ. No cambiar de contexto manteniendo un bloqueo cuyo dueño queda suspendido.

La interfaz actual de políticas selecciona `ProcessId`. Antes de admitir varios threads dentro de un PCB, acordar cómo identificar el thread ejecutable y actualizar coherentemente proceso, scheduler, contexto, métricas y pruebas. No reutilizar un ID de proceso como ID de thread sin explicar su semántica. Este plan no modifica todavía los headers.

Las APIs deben seguir siendo pequeñas. No definir de una vez todas las llamadas al sistema ni un framework de eventos. Registrar las decisiones del protocolo de procesos y IRQ en un ADR al concretarlas, porque todavía están abiertas.

## 4. Paquetes de trabajo

Cada paquete termina con evidencia y una integración pequeña. Los nombres de ramas son ejemplos, no ramas ya creadas.

| ID | Dueño y rama sugerida | Trabajo | Depende de | Evidencia para integrar |
|---|---|---|---|---|
| A1 | OS-A, `feature/kernel-entry` | Fijar herramientas/dependencias; generar ELF e imagen Limine; adaptador, `_start`, COM1 y validación de BootInfo | Contrato aceptado | Arranque repetible en QEMU, `.bss` en cero y diagnóstico de entrada |
| B1 | OS-B, `feature/physical-pages` | Asignador sencillo de páginas completas, reservas y contadores; elegir lista o bitmap y explicar la elección | Acuerdo de API y mapa de memoria | Pruebas reales de lógica: reservas, regiones no alineadas, agotamiento y liberación válida |
| A2 | OS-A, `feature/early-exceptions` | GDT/IDT, entrada de excepciones y diagnóstico útil; interfaz del timer | A1 | Excepción controlada; un tick observable sin planificador |
| B2 | OS-B, `feature/task-lifecycle` | Estados, descriptores privados, IDs, creación/terminación y observación | Acuerdo de contexto; B1 para recursos reales | Transiciones válidas e inválidas verificadas; fallo de creación libera recursos adquiridos |
| J1 | Ambos | Asignador en QEMU; tablas y pila propias; preservar datos del arranque | A1, B1, backend de paginación de A | Reservas intactas y ejecución después de reemplazar tablas/pila |
| B3 | OS-B, `feature/scheduler-rr` | Selección Round Robin pura, cola/orden del mecanismo y contadores | B2 y contrato de procesos | Selección determinista; no elige bloqueados; caso sin candidatos definido |
| A3 | OS-A, `feature/context-switch` | Contexto inicial de tareas y cambio Assembly; separar frame de IRQ del contexto cooperativo | API de contexto y excepciones | Dos pilas y contextos sin corrupción bajo cesión voluntaria |
| J2 | Ambos | Integrar procesos, RR y contextos; primero cooperación, después quantum por timer | B3, A3; A2 para preempción | Dos tareas reales alternan; en versión preemptiva, una tarea sin yield no monopoliza CPU |
| B4 | OS-B, `feature/kernel-demo` | Cargas simples e impresión de instantáneas públicas; bloqueo/despertar solo si el mecanismo está listo | J2 | Datos de ejecución reales, unidades claras e invariantes conservadas |
| J3 | Ambos | Regresión, revisión cruzada, documentación y empaquetado de entrega | Hito alcanzado | Otro compañero reproduce la demo desde las instrucciones |

B2 y B3 pueden empezar como lógica sin hardware mientras A1 se construye. Eso permite avanzar, pero las pruebas locales no reemplazan J1/J2. Un stub puede facilitar compilación si está identificado; no demuestra ejecución real.

## 5. Calendario orientativo de siete jornadas

El reparto presupone bloques diarios de trabajo concentrado. Si no hay tiempo para un paquete, se aplica el recorte de alcance siguiente; no se acumulan todos los pendientes al último día.

| Jornada | OS-A | OS-B | Punto conjunto al cierre |
|---|---|---|---|
| 1 | Preparar toolchain, dependencias y ELF/entrada | Empezar B1 con lógica pura y datos sintéticos | APIs mínimas, reparto de archivos y una base común en Git |
| 2 | Terminar arranque A1 y salida COM1 | Cerrar reservas/asignación B1; empezar estados B2 | Kernel entra en QEMU; comparar mapa real con requisitos del asignador |
| 3 | Excepciones A2 y backend de paginación | Integrar asignador y recursos de B2 | Asignación real sin invadir memoria reservada |
| 4 | Activación de tablas/pila propias; preparar contexto A3 | Memoria virtual genérica y selección B3 | J1: base del kernel verificable; empezar integración de contextos |
| 5 | Cerrar contexto cooperativo y timer aislado | Mecanismo RR y tareas de demo | J2 cooperativo: dos tareas con pilas independientes |
| 6 | Integrar preempción, si la cooperación es estable | Métricas B4 y casos idle/bloqueo/despertar necesarios | J2 preemptivo o entrega explícita del hito cooperativo |
| 7 | Corregir fallos y reproducir entorno | Documentar resultados, límites y pendientes | J3: demo real, revisión cruzada y traspaso completo |

```mermaid
flowchart LR
    AGREEMENT["Acuerdo de APIs y archivos"] --> A1["OS-A: ELF, entrada y serie"]
    AGREEMENT --> B1["OS-B: asignador y estados probados localmente"]
    A1 --> BASE["Integración: memoria y entorno propios"]
    B1 --> BASE
    A1 --> A2["OS-A: excepciones, timer y contextos"]
    B1 --> B2["OS-B: procesos y selección RR"]
    BASE --> COOP["Integración: dos tareas cooperativas"]
    A2 --> COOP
    B2 --> COOP
    COOP --> PREEMPT["Preempción y métricas si queda tiempo"]
    COOP --> DELIVERY["Regresión y documentación del hito real"]
    PREEMPT --> DELIVERY
```

Aquí las flechas significan **prerrequisitos de trabajo**, no dependencias entre headers ni llamadas del sistema.

## 6. Qué recortar si algo se retrasa

- Si al cierre de la jornada 2 el kernel no entra, OS-A se concentra en A1 y OS-B ayuda a validar ELF/BootInfo; mantiene sus pruebas de lógica, pero no inicia filesystem ni shell.
- Si al cierre de la jornada 4 no hay memoria propia estable, entregar primero la base del kernel. No avanzar a cambio de contexto sobre pilas o reservas inseguras.
- Si los contextos cooperativos fallan, corregirlos antes de conectar el timer. Presentar cooperación como cooperación, no como preempción.
- Si se alcanza el hito preemptivo, el siguiente extra puede ser FCFS y una comparación pequeña con la misma carga. Después se implementan los requisitos de threads, sincronización, shell, VFS y deadlocks en las semanas siguientes. Lottery e IPC adicional se posponen si consumen tiempo de esos requisitos.
- Reservar la última jornada para estabilizar y explicar. No añadir otro módulo grande ese día.

El contrato no se simplifica a escondidas para llegar a la fecha. Se pueden conservar reservas temporales si todavía existen referencias; no afirmar recuperación de memoria que no se hizo. Si una parte del perfil no está implementada, registrarla expresamente en CURRENT_STATE.md.

## 7. Cómo integrarse sin pisarse

Antes de crear ramas, registrar la base inicial del repositorio en Git. Cada paquete usa una rama corta y una revisión del otro integrante. OS-A coordina los archivos centrales de compilación e inicialización; OS-B no los modifica a la vez: comunica el nuevo inicializador/header que hay que conectar. Los archivos compartidos requieren aviso previo.

Cada día integrar el avance que pasa sus comprobaciones, probar la imagen real cuando exista y guardar el comando y resultado. No esperar a que ambas ramas acumulen todo el OS. Una integración fallida se corrige antes de añadir nuevas capas.

Para cada paquete, el responsable deja:

- Archivos cambiados y API pública utilizada o añadida.
- Comando exacto de compilación/prueba y resultado real.
- Invariantes y errores comprobados, límites y pendientes.
- Siguiente tarea independiente para el compañero.
- Actualización de CURRENT_STATE.md cuando cambie lo que compila o se ejecuta.

Usar las comprobaciones existentes y añadir pruebas de comportamiento relevantes al implementar. No repetir toda una revisión documental por cada comentario ni construir mocks o frameworks grandes para demostrar lógica sencilla.

## 8. Cómo aprovechar la cuota de Codex

Dar al agente un paquete concreto, no "termina todo el OS". Una sesión puede leer README, CURRENT_STATE, el README del módulo, su ADR y este plan; no necesita volver a consumir toda la guía histórica.

Ejemplo de encargo para OS-B:

> Implementa B1 según el contrato acordado. Trabaja en kernel/memory y tests/memory. Antes de cambiar interfaces identifica consumidores; no toques el arranque ni el planificador. Verifica reservas, agotamiento y errores reales, documenta el comando y actualiza el estado. Mantén todo el texto explicativo en español.

Ejemplo de encargo para OS-A:

> Implementa A1 con el perfil ADR-004. Mantén los headers Limine en arquitectura y conserva BootInfo v1. Genera un ELF conforme al contrato y una entrada observable por COM1; no simules éxito de QEMU. Coordina los archivos de compilación y documenta versiones, comandos y fallos pendientes.

Antes de perder acceso al agente, dejar código, instrucciones reproducibles y tareas pendientes en el repositorio. Las capturas y logs de la defensa deben salir del programa real; no generarlos como ilustración de una función inexistente.

## 9. Ruta hasta la entrega de diciembre

El objetivo es terminar una versión mínima que cubra los nueve requisitos **durante noviembre**, dejando margen para errores, experimentos y defensa. Las fechas son metas de coordinación, no estimaciones verificadas de horas. Si el avance real cambia, mover el siguiente hito y actualizar CURRENT_STATE; conservar al menos una semana de estabilización antes de la fecha exacta del curso.

| Semana de 2026 | OS-A | OS-B | Hito conjunto |
|---|---|---|---|
| 5–11 octubre | A1/A2, backend de paginación | B1/B2 y selección B3 | Base arrancable o identificación precisa del bloqueo; no prometer módulos superiores |
| 12–18 octubre | Contextos, timer y tablas propias estables | Procesos y RR en ejecución, métricas | Dos tareas reales; preempción y reservas verificadas |
| 19–25 octubre | Entrada de modo usuario y llamadas; entrada/salida de consola | Ciclo de vida de procesos, PCB y threads; despacho mínimo de llamadas | Camino de usuario a servicio validado; proceso y thread claramente diferenciados |
| 26 octubre–1 noviembre | Shell y comandos mediante ABI mínima | Sincronización: una primitiva completa y demo de contención | Shell funcional y threads coordinados sin carreras en la demo |
| 2–8 noviembre | VFS/RAMFS y comandos de archivos | Grafo de espera y demo de detección de deadlocks; prevención como experimento adicional | Archivo creado/leído y escenario de interbloqueo explicado y reproducible |
| 9–15 noviembre | Integración, consola y recuperación ante errores | Casos de error, métricas y comparación de políticas | Versión mínima con los nueve requisitos; cerrar cualquier requisito faltante antes de extras |
| 16–22 noviembre | Manual en Linux y verificación en Windows | Experimentos e informe con resultados reales | Otro integrante reproduce la compilación, ejecución y experimentos |
| 23–29 noviembre | Integración del loader propio y regresión de ambas rutas | Revisión cruzada, límites y preparación de defensa | Mismo kernel con ambos loaders; todos explican interfaces y resultados |
| 30 noviembre–6 diciembre | Congelar cambios grandes y ensayar demo | Corregir fallos y completar entregables | Versión de entrega reproducible y copia de respaldo |
| Segunda semana de diciembre | Solo correcciones críticas verificadas | Presentación y defensa | Entrega en el día que confirme el docente |

La integración del loader propio se prueba desde que entregue un BootInfo válido; la fila de finales de noviembre marca el límite de regresión, no el primer contacto entre equipos. Los integrantes del bootloader trabajan en paralelo todo el periodo y avisan a OS-A cuando cada etapa esté disponible.

La división de módulos posteriores cambia de forma deliberada: cuando la plataforma básica está estable, OS-A toma shell y VFS; OS-B continúa con threads, sincronización y deadlocks. Registrar ese cambio de responsabilidades antes de editar archivos nuevos. Ambos revisan el diseño de la ABI de usuario, porque OS-A posee la entrada específica de arquitectura y OS-B el despacho genérico.

## 10. Prioridades cuando la asistencia sea limitada

Usar esta semana para resolver los trabajos que suelen necesitar más depuración cruzada: generación del ELF, entrada real, paginación, excepciones y fronteras entre contextos y estados. OS-B también puede dejar pruebas de lógica y cargas deterministas que el equipo ejecute después sin depender del agente.

Antes de terminar cada sesión, registrar versiones, comandos exactos, error pendiente y siguiente paquete. Los compañeros con menos acceso a asistentes pueden reproducir pruebas, revisar código pequeño, completar documentación de resultados e implementar paquetes acotados con contratos claros; no depender de que una persona revise siempre todo el repositorio.

La comprensión es parte de la evaluación: cada responsable prepara su explicación y evidencia. Cada paquete termina con compilación, ejecución o pruebas de lógica reales, además de la ayuda que haya proporcionado un agente.

Los [diagramas de comportamiento](architecture/diagrams.md) ayudan a leer el plan sin conocer todo el código. La [planificación general](planning.md) conserva la arquitectura y los prerrequisitos; este documento concreta el reparto y el calendario del equipo.
