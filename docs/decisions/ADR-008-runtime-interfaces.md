# ADR-008: Contratos de tareas y contextos de kernel

## Estado

D1–D6 aceptados por el usuario el 2026-10-17 para C0 / issue #1. El contrato público
`context.hpp` concreta preparación y cambio cooperativo, errores y propiedad prestada.
Su implementación y demo pertenecen a A3; la integración con procesos e IRQ pertenece a J2.

## Contexto verificado

La base `61d04e9` integra B2 y B3 mediante PR #25/#26: descriptores privados, transiciones
y selección Round Robin con pruebas host. Los fuentes de procesos y scheduler todavía
no están en `kernel_sources`, por lo que esa integración no ejecuta tareas en QEMU.

ADR-007 ya concreta asignación física, errores y propiedad de memoria. ADR-006 fija
el callback PIT con IF=0, sin espera, asignación ni cambio de tarea. Faltan las fronteras
entre contexto cooperativo, frame IRQ, estados y vida de las pilas.

## Contrato público de A3

`arch/x86_64/context.hpp` declara `KernelContext`, `prepare_context` y `switch_context`.
La preparación requiere una pila alineada a 16 bytes de al menos 4 KiB; ese mínimo no
garantiza capacidad para cualquier entrada. Devuelve errores explícitos para argumentos,
alineación, tamaño o desbordamiento de dirección y deja un contexto inválido al fallar.
Arquitectura no libera pilas. La demo de core será el primer consumidor en A3; J2 deberá
conectar el contexto a los recursos de process sin exponer el PCB. El ABI BootInfo no cambia.

## D1. Alcance y evolución de ProcessId

Conservar BootInfo v1 y las APIs de B2/B3 mientras A3 demuestra dos contextos de kernel
en el mismo espacio de direcciones. `ProcessId` identifica provisionalmente una tarea
con una sola unidad de ejecución; no acredita aislamiento de procesos de usuario.

En B5 se separarán PCB (recursos y espacio de direcciones) y thread (contexto, pila y
estado ejecutable). Esa separación requerirá un cambio coordinado de identificadores,
consumidores y pruebas; no se presupone que ProcessId sea para siempre un ThreadId.
No introducir ahora un PCB/thread completo ni reservar campos especulativos en BootInfo.

## D2. Propiedad de estado, contexto y pila

| Área | Propiedad y responsabilidad acordada |
|---|---|
| `process` | Descriptores, IDs, transiciones y, al integrar J2, recursos de la tarea y vida útil de su contexto/pila |
| `arch/x86_64` | Tipos mínimos de contexto, preparación y guardado/restauración; toma prestada la pila, no asigna ni libera recursos |
| Mecanismo de `scheduler` | Coordinación de despacho y selección; consume APIs públicas, no modifica PCB ni incluye headers privados |
| Política RR | Selección pura sobre candidatos; conserva el contrato de ADR-003 |
| Demo A3 en `core` | Dos pilas estáticas alineadas en memoria Kernel, de vida completa durante la demo aislada |

La demo A3 puede validar arquitectura sin añadir todavía contextos a los descriptores B2.
Se acuerdan dos pilas de 16 KiB, sin heap ni modificación de tablas activas. Las pilas
estáticas de la demo no tendrán guarda; ese límite debe constar en su evidencia y no
se confundirá con la guarda de la pila de arranque J1.

## D3. Cambio cooperativo de A3

Usar un contexto cooperativo que conserve RSP, continuación y los registros
preservados por System V (`rbx`, `rbp`, `r12`–`r15`). La continuación puede residir en
la pila guardada; el layout exacto y sus aserciones se publicarán junto al Assembly de A3.
No guardar solo RSP si el frame correspondiente no conserva el resto del contrato.

Las operaciones acordadas son preparar un contexto sobre una pila prestada y cambiar
entre contexto saliente y entrante. La preparación deberá validar puntero, capacidad y
alineación antes de escribir, y devolver un error explícito sin dejar un contexto utilizable
si falla. El cambio exige contextos válidos y pilas vivas; no asigna memoria ni espera.

Entrar y salir del cambio con IF=0, DF=0 y la alineación de llamada System V. El coordinador
guarda el estado previo de interrupciones y lo restaura al reanudar la misma operación;
arquitectura no habilita IRQ de forma implícita al cambiar de tarea. Los flags aritméticos
no forman parte del contrato cooperativo. SIMD/FPU siguen fuera del perfil actual.

La entrada nueva pasa por un trampolín. Si termina la función de una tarea, debe transferir
control al coordinador y no retornar a una dirección inventada. No cambiar de contexto
mientras se posea un bloqueo cuyo dueño necesite seguir ejecutándose.

## D4. Coordinación de estados y ausencia de candidatos

En J2, el mecanismo recibe el motivo de salida (cesión, bloqueo o fin) y coordina mediante
la API pública de `process` antes de seleccionar al siguiente. `process` no llama de vuelta
al scheduler; conservar la dependencia en una sola dirección.

La operación se serializa en una CPU con IF=0. Antes de `schedule()` no puede quedar otra
tarea en `Running`; después de seleccionar, como máximo una queda en ese estado. Una
cesión vuelve al final del orden ejecutable; bloqueo excluye candidatos y despertar
reanuda por `make_runnable`. Las transiciones inválidas conservan los errores de B2.

El coordinador de ejecución conserva un contexto y pila propios. Si no hay candidatos,
vuelve a ese contexto o a su ruta idle; no restaura un contexto nulo ni necesita crear
un ProcessId ficticio para la ausencia de tareas. A3 solo prueba cooperación, no idle
preemptivo ni carreras entre bloqueo y despertar.

## D5. Frame de IRQ separado y evolución a J2

Conservar el frame de IRQ de arquitectura separado del contexto cooperativo. Una IRQ
puede interrumpir cualquier instrucción y exige preservar los registros generales y el
frame de retorno de CPU; el contrato System V de una llamada no basta. No convertir un
tipo en otro mediante casts ni imponer el layout privado de Assembly a procesos.

El callback PIT de A2 mantiene su contrato actual y no llama a `schedule()` ni cambia
de pila. J2 añadirá una ruta explícita de coordinación al retorno de IRQ, con actualización
de estados y confirmación del PIC antes de abandonar el frame. Debe probarse en QEMU
antes de declarar preempción: A3 no modificará silenciosamente ese callback.

Los offsets públicos o helpers que necesite J2 deberán salir de arquitectura y tener
aserciones de layout y prueba real de preservación. La selección RR no incorpora
instrucciones de CPU ni conoce esos offsets.

## D6. Terminación, recursos y observación

Ninguna pila ni contexto se libera mientras la CPU todavía los utiliza. Al añadir recursos
en J2, el coordinador debe recuperar su propia pila antes de finalizar la liberación de la
tarea saliente. La creación fallida revierte las reservas adquiridas antes de publicar
un ID ejecutable. Las pilas estáticas de A3 no se liberan durante la demo.

`terminate_process` de B2 hoy libera solo una ranura lógica. Su comportamiento no autoriza
liberar una futura pila activa: J2 debe conectar y comprobar ese protocolo antes de añadir
recursos a la operación. Los fallos recuperables no provocan pánico; una invariante rota
durante el cambio necesita diagnóstico controlado.

Las instantáneas se leen con el mismo protocolo de una CPU e IF=0. `runnable_count` refleja
el gestor de procesos. En B3, `context_switches` conserva su significado documentado de
selecciones exitosas; J2 acordará cómo distinguirlas de transferencias físicas. No usar
ese contador como evidencia de tareas ejecutándose antes de integrar los contextos.

## Consumidores y validación

| Paquete | Cambio posterior y evidencia necesaria |
|---|---|
| C0 | Revisar D1–D6, concretar declaraciones públicas mínimas y sus consumidores; formato y headers/ABI coherentes |
| A3 | Contexto y Assembly en arquitectura, demo aislada de dos pilas y prueba QEMU de continuación, registros y contrato IF |
| J2 | Conectar B2/B3 con contextos, retorno de IRQ, idle y vida de recursos; probar primero cooperación y luego preempción |
| B5 | Separar PCB/thread y coordinar la evolución de ProcessId con scheduler, syscalls y observación |

La aprobación D1–D6 permite implementar A3. C0 mantiene su revisión e integración
pendientes hasta publicar el contrato y comprobar sus consumidores. Compilar headers no acredita cambio de contexto.
La demo A3 debe repetirse sin corrupción de registros/pilas y conservar los siete casos
de arranque actuales. J2 debe mostrar también que una tarea sin yield no monopoliza CPU.

## Alternativas y consecuencias

Introducir threads de usuario completos ahora ampliaría C0 y retrasaría A3; reutilizar el
frame cooperativo para IRQ perdería registros que una llamada normal permite modificar.
La propuesta conserva las fronteras actuales y exige dos integraciones explícitas. La tabla
estática y una sola CPU son límites educativos; no acreditan SMP ni aislamiento de usuario.

## Referencias

- [Issue #1: C0](https://github.com/sandra-aliaga/so-minios/issues/1).
- [ADR-003](ADR-003-policy-mechanism-separation.md), [ADR-006](ADR-006-a2-interrupts-and-timer.md)
  y [ADR-007](ADR-007-physical-pages-and-owned-paging.md).
- [Dependencias](../architecture/dependencies.md) y [plan de trabajo](../OS_WORK_PLAN.md).

## Implementación A3 en revisión

`context.cpp` fija un frame inicial de 64 bytes con aserciones de offsets; `context.S`
conserva los seis registros de System V y la continuación. La variante `kernel_context`
consume la API desde core, sin dependencias de process/scheduler ni cambios al PIT.
Consultar [A3_RUNBOOK.md](../boot/A3_RUNBOOK.md) para reproducción y límites.

## Continuación en J2

C0 y A3 quedaron integrados en PR #29/#30. ADR-009 concreta recursos, transiciones,
idle y el puente posterior al EOI que retiene el frame IRQ completo hasta `iretq`.
Consultar [ADR-009](ADR-009-preemptive-runtime.md).
