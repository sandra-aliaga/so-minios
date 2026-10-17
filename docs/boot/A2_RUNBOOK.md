# A2: Interrupciones y ticks observables

## Reproducir

Usar el mismo entorno de [A1](A1_RUNBOOK.md), con QEMU 9.0 o posterior y OVMF instalados.
QEMU 8.2 de Ubuntu 24.04 bloquea las IRQ del PIC cuando el APIC está globalmente
desactivado; consultar la reproducción y la corrección oficial en [CI.md](../CI.md).

```sh
make test
make format-check lint
make run
```

El arranque normal imprime `MINIOS_BOOT_OK`, instala las tablas propias y produce:

```text
MINIOS_IRQ_READY
MINIOS_IRQ_REGISTERS_OK
MINIOS_TIMER_OK ticks=10 hz=100 stopped=1
```

Los mensajes describen pruebas reales: retorno de IRQ con registros/CF preservados, ticks recibidos y callback coherente. La salida se realiza fuera del handler; después de diez ticks se enmascara IRQ0 y se detiene el kernel. Esto todavía no ejecuta procesos ni demuestra planificación.

`make test` incluye seis recorridos QEMU; los logs están en `build/smoke/<caso>/serial.log`:

| Caso | Evidencia |
|---|---|
| normal | BootInfo aceptado, retorno IRQ y diez ticks |
| bad_magic | Rechazo de identificación BootInfo |
| bad_map | Rechazo de reserva de mapa inválida |
| exception | UD2, vector 6, diagnóstico fatal temprano |
| protection | Selector DS inválido, vector 13 con error y RIP, después de GDT propia |
| nmi | `int $2`, vector 2 con IST propia y parada fatal |

La prueba NMI es una interrupción software del vector; no inyecta una NMI física. Las excepciones siguen siendo fatales y muestran vector, error, CR2 para fallo de página y RIP. No se prueba todavía doble fallo provocado ni guardas de pila.

## Leer la implementación

- `arch/x86_64/src/gdt/`: layout TSS, descriptores y recarga CS/segmentos/TR.
- `arch/x86_64/src/interrupts/early_exceptions.*`: gates, IST y diagnóstico fatal.
- `arch/x86_64/src/interrupts/irq.S`: guardado de registros y retorno `iretq`.
- `arch/x86_64/src/interrupts/pic_pit.cpp`: remapeo, máscaras, divisor y EOI.
- `arch/x86_64/src/interrupts/verify_irq.S`: patrones en registros alrededor de IRQ real.
- `drivers/timer/`: ticks e instantánea pública, sin dependencia del planificador.
- `core/src/kernel_entry.cpp`: orden de inicialización y conexión del callback de demo.

El [ADR-006](../decisions/ADR-006-a2-interrupts-and-timer.md) explica el contrato de IF, política NMI, EOI y restricciones del callback. B puede consumir `timer.hpp`; cambiar de tarea desde ese callback requiere el trabajo A3/J2 y acuerdo sobre el contexto. No liberar reservas temporales por haber instalado GDT/IDT: siguen vivas la pila principal, BootInfo y tablas del loader.
