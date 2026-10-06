# ADR-001: Arquitectura del kernel

## Estado

Aceptado.

## Contexto

MiniOS debe mostrar conceptos de sistemas operativos en un proyecto que los estudiantes puedan leer, modificar y defender. El destino es x86-64 con QEMU, C++ y Assembly.

## Decisión

Usar un kernel monolítico modular con fronteras públicas explícitas. Seguir la filosofía educativa de xv6 mediante una implementación independiente, sin hacer un fork ni copiar su código. Mantener operaciones de arquitectura en `kernel/arch/x86_64/` y la futura shell en espacio de usuario.

## Alternativas consideradas

Un microkernel añade complejidad de IPC y ciclo de vida de servicios al alcance inicial. Un monolito sin estructura es fácil de iniciar, pero dificulta trabajo independiente y revisión. Un fork de xv6 incumpliría la implementación propia.

## Consecuencias

Los subsistemas compartirán espacio de direcciones, por lo que interfaces, revisión y pruebas deben mantener propiedad y reglas de concurrencia. Los headers públicos son pequeños y las estructuras privadas permanecen locales. La fase 0 proporciona contratos, no un kernel ejecutable.
