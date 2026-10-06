# Documentación del kernel

Cada módulo mantiene su README, API pública e invariantes. Las reglas compartidas están en la [visión de arquitectura](../architecture/overview.md) y las [dependencias](../architecture/dependencies.md); la frontera con el loader se explica en la [documentación de arranque](../boot).

Todavía no hay un ejecutable del kernel ni una secuencia de inicialización implementada. Antes de implementar, documentar orden de entrada, estado de máquina requerido, disponibilidad de asignación de memoria, estado de interrupciones y tratamiento de errores de cada etapa. Reservar pánico y comprobación de invariantes para fallos irrecuperables o invariantes rotas; las solicitudes inválidas y los errores recuperables necesitan resultados explícitos.

Añadir documentos de ejecución detallados cuando exista el mecanismo correspondiente, con validación reproducible en QEMU y enlaces al módulo responsable. No presentar como funcionales el arranque, la memoria o la planificación durante la fase 0.
