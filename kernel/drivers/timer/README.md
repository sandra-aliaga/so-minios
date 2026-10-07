# Temporizador

A2 implementa ticks sobre la API pública de arquitectura PIC/PIT. `timer.hpp` publica inicialización, callback, instantánea y parada; el módulo no incluye el planificador.

En una CPU, cada operación pública guarda IF, deshabilita IRQ y restaura su valor previo. El callback recibe el contador acumulado con IF=0; debe retornar sin esperar, imprimir, asignar memoria ni habilitar interrupciones. `snapshot()` devuelve una copia y `stop()` enmascara IRQ0 antes de retirar el callback.

La frecuencia publicada es la solicitada; el divisor entero introduce aproximación. Los ticks no son tiempo civil. No hay soporte SMP ni cambio de tarea. Ver [ADR-006](../../../docs/decisions/ADR-006-a2-interrupts-and-timer.md) y [A2_RUNBOOK.md](../../../docs/boot/A2_RUNBOOK.md).
