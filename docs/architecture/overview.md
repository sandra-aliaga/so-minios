# Visión de la arquitectura

MiniOS es un kernel monolítico modular para x86-64, escrito en C++ y Assembly. Es una implementación educativa independiente, inspirada en la claridad de xv6 y sin copiar su código. La fase 0 establece interfaces y responsabilidades; las capacidades de ejecución descritas aquí son futuras.

## Fronteras

El código de arranque convierte datos del loader a `BootInfo`; el kernel no consume estructuras privadas del loader. Arquitectura se encarga de instrucciones de CPU, excepciones, tablas de descriptores, operaciones de paginación y cambios de contexto. `core` coordina inicialización, pánico e invariantes. Los controladores ofrecen abstracciones de terminal, teclado y temporizador.

El gestor de procesos posee descriptores, estados y estadísticas. El mecanismo del planificador coordina despacho mediante la API de procesos y el cambio de contexto de arquitectura; las políticas eligen candidatos elegibles sin ser dueñas de su estado. Memoria separa asignación física, mapeo virtual, heap y reemplazo opcional. Sincronización, IPC, despacho de llamadas y VFS/RAMFS conservan responsabilidades propias.

El monitor lee instantáneas públicas y solicita cambios mediante controles explícitos. La futura shell y las demos de usuario acceden mediante llamadas validadas, sin incluir headers del kernel. Observar la ejecución y registrar diagnósticos son tareas distintas: el monitor presenta estado estructurado y depuración registra eventos.

## Reglas de errores y estado

Los fallos recuperables y las solicitudes inválidas devuelven resultados explícitos. Los fallos de inicialización se propagan a `core`, que decide si puede continuar el arranque. Las invariantes rotas y estados irrecuperables usan pánico centralizado. No dispersar bucles de detención por módulos sin relación.

Invariantes: cada proceso en ejecución pertenece a una sola CPU; un proceso bloqueado no aparece en colas ejecutables; las páginas asignadas no están libres; el monitor no modifica estado privado. Cada módulo debe concretarlas antes de implementar comportamiento.

Los headers con declaraciones no establecen un modelo de concurrencia. Antes de implementar, definir propiedad y orden de bloqueos, enmascaramiento de interrupciones, obligaciones del llamador y esperas. Las instantáneas necesitan reglas de coherencia y desbordamiento sin exponer punteros mutables.

## Interfaces públicas

Los headers públicos van en `include/minios/<module>/` y las implementaciones y headers privados, en `src/`. `shared/include/minios/boot/` es la frontera loader/kernel. Evitar headers gigantes de utilidades compartidas. Los tipos pequeños de observación pueden ser públicos; colas, tablas, almacenamiento de políticas y registros de dispositivos siguen privados.

Las decisiones se registran en [ADRs](../decisions/README.md). Consultar [dependencias](dependencies.md), [planificación](../planning.md) y [plantilla de módulo](module_template.md).

## Lectura visual

Los [diagramas de comportamiento](diagrams.md) muestran cómo se espera que interactúen los módulos. Cada figura aclara si sus flechas indican llamadas, transiciones o requisitos de trabajo. Las dependencias de headers siguen en dependencies.md. La [división de tareas](../OS_WORK_PLAN.md) usa estas fronteras para que dos integrantes avancen en paralelo.
