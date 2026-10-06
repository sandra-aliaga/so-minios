# Plan de desarrollo

Para tareas y responsables concretos, empezar por [el plan paralelo del OS](OS_WORK_PLAN.md); la [consigna](COURSE_REQUIREMENTS.md) define lo obligatorio y los [diagramas](architecture/diagrams.md) muestran comportamiento esperado. La entrega vence en la segunda semana de diciembre de 2026; esta semana se busca adelantar la base, no declarar terminado el proyecto.

Las fases orientan la coordinación, no imponen una secuencia rígida. El alcance inicial autorizado es la fase 0. Las declaraciones y comprobaciones locales no completan fases posteriores.

| Fase | Objetivo | Evidencia antes de avanzar |
|---|---|---|
| 0 | Repositorio, arquitectura y documentación | Contratos revisados y comprobaciones locales correctas |
| 1 | Arranque hasta la entrada del kernel | Entrada reproducible en QEMU mediante loader y BootInfo acordados |
| 2 | Terminal, arquitectura, interrupciones y temporizador | Salida observable y demos repetibles de interrupciones y temporizador |
| 3 | Fundamentos de memoria física y virtual | Invariantes de asignación y mapeo, y comprobaciones de errores |
| 4 | Procesos, PCB y cambio de contexto | Estados documentados y demo controlada de cambios de contexto |
| 5 | Planificador base | Corrección de estados ejecutables y métricas iniciales |
| 6 | Monitor educativo y preparación de shell | Instantáneas, controles y requisitos de interfaz de usuario |
| 7 | Sincronización, llamadas y sistema de archivos básico | Frontera de usuario validada, shell y demos de bloqueos y RAMFS |
| 8 | Políticas alternativas | Corrección y cambio seguro entre políticas elegidas |
| 9 | Benchmarks y experimentos | Cargas reproducibles, mediciones e informes comparativos |
| 10 | Integración del loader propio y estabilización | Ambas rutas cumplen el contrato y pasan demos de regresión |

La shell de usuario depende de llamadas al sistema y ejecución de usuario; no puede terminar en la fase 6 sin adelantar esas bases. La fase 6 prepara contratos del monitor y la fase 7 aporta la frontera real. El loader propio puede desarrollarse en paralelo desde la fase 0 e integrarse definitivamente en la fase 10.

## Siguiente tarea de implementación

Usar el contrato aceptado de ADR-004, materializar compilador y enlazador y fijar versiones y adquisición de Limine y OVMF; después implementar la ruta mínima de fase 1 hasta entrada al kernel con diagnóstico observable en QEMU. Aislar la entrada de los adaptadores específicos. No iniciar experimentos de planificación o memoria antes de sus mecanismos.

## Acuerdos pendientes

- Implementación y versiones del toolchain, linker y dependencias para el perfil ELF64/HHDM ya acordado.
- Integración del loader de desarrollo y validación de transferencia del loader propio.
- Eventos entre procesos y planificador y reglas de concurrencia; el arranque inicial ya está limitado a una CPU.
- ABI de llamadas, permisos y copia de instantáneas del monitor.
- Relojes y unidades, desbordamiento de contadores, cambio seguro de políticas y semillas de benchmarks.

## Perfil académico acordado

ADR-004 fija UEFI/QEMU, ELF64 estático con base virtual superior y ubicación física contigua flexible, HHDM y cuatro niveles. La base de páginas propias es 4 KiB y el diagnóstico inicial COM1. El OS implementa asignación física y tablas propias. Round Robin es la política base; FCFS y Lottery se comparan después. El loader demuestra carga y `.bss`, mapa final y salida UEFI, pila y transferencia. El OS demuestra reservas, fallos de página y recuperación segura. No hay implementación de esos mecanismos todavía.
