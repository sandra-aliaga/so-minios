# ADR-006: Interrupciones y temporizador inicial

## Estado

Aceptado para A2 en el perfil educativo QEMU q35, qemu64 y una CPU.

La ejecución de este perfil requiere QEMU 9.0 o posterior: versiones como QEMU 8.2
encaminan incorrectamente las IRQ del PIC cuando APIC está globalmente desactivado.
La [corrección de QEMU](https://github.com/qemu/qemu/commit/c2e6d7d8e7fc270a90c61944ef36574b1549ddcf)
ya está incluida en 9.0. No cambia la decisión PIC/PIT; [CI.md](../CI.md) documenta la reproducción.

## Decisión

Usar PIC 8259 remapeado a vectores 32–47 y PIT canal 0 en modo 2, con frecuencia solicitada de 100 Hz. El divisor es `1193182 / frecuencia`; los ticks son eventos, no una medición exacta del tiempo civil. Desactivar APIC local heredado y seleccionar la ruta PIC mediante IMCR antes de habilitar interrupciones. APIC, SMP y calibración quedan fuera de A2.

El kernel instala GDT propia (código 0x08, datos 0x10, TSS 0x18), TSS de 104 bytes y pilas estáticas de 16 KiB: IST1 para doble fallo e IST2 para NMI. Permanecen en la reserva Kernel. No se libera memoria del loader ni se reemplazan aún sus tablas de páginas o la pila principal. RSP0 queda sin configurar hasta la fase de usuario; no habilitar ring 3 con esta TSS.

La IDT conserva 32 excepciones fatales y añade 16 IRQ válidas. La entrada IRQ guarda los 15 registros generales, alinea la pila para System V, limpia DF al entrar a C++ y restaura registros y frame CPU mediante `iretq`. El kernel se compila sin SIMD y red zone. La prueba de retorno verifica registros y CF alrededor de una IRQ real.

## Orden e invariantes

1. Entrar con IF=0 y disponer de diagnóstico serie e IDT temprana.
2. Enmascarar NMI por CMOS durante el reemplazo GDT/TSS/IDT; preservar el estado CMOS anterior.
3. Configurar ruta PIC, remapear y enmascarar todas sus líneas.
4. Restaurar la máscara NMI; instalar callback y programar PIT antes de desenmascarar IRQ0.
5. Solo entonces ejecutar `sti; hlt; cli`, sin ventana de espera perdida entre habilitación y reposo.

El controlador no importa el planificador. Inicialización conecta arquitectura → controlador timer → callback consumidor. Callback con IF=0, sin espera, impresión, asignación ni habilitación de IRQ. EOI se envía después del callback; IRQ de esclavo confirma primero esclavo y después maestro. IRQ7/15 espurias consultan ISR y evitan EOI al PIC que no emitió el evento. Todas las líneas salvo IRQ0 siguen enmascaradas.

`timer::snapshot`, `initialize` y `stop` protegen estado guardando y restaurando IF en una CPU. `stop` enmascara IRQ0 y elimina callbacks antes de restaurar IF. Las APIs de arquitectura `start_pit`/`stop_pit` exigen IF=0; no son primitivas SMP. El callback no puede cambiar de tarea en A2: A3 deberá acordar el frame de contexto y protocolo de despacho antes de preemptar.

## NMI y fallos

NMI no depende de IF ni del PIC. Su política es diagnóstico fatal y parada, con IST propia; no retorna ni toma bloqueos. Doble fallo también es fatal y usa otra IST. Las pilas carecen aún de páginas de guarda. La prueba `int $2` verifica el vector y la transición IST, pero no reproduce una NMI física ni acredita recuperación o anidamiento. El control CMOS es específico del perfil PC/QEMU; no constituye un protocolo universal para otros equipos.

## Alternativas

APIC/HPET permitirían evolucionar a SMP, pero añaden MMIO, descubrimiento ACPI y calibración. Se posponen para concentrar A2 en entrada, preservación y retorno de interrupciones observables. PIC/PIT son suficientes para el perfil de una CPU y deben sustituirse deliberadamente si cambia ese perfil.

## Referencias

- [Intel SDM, volumen 3: interrupciones, TSS e IST](https://www.intel.com/content/www/us/en/developer/articles/technical/intel-sdm.html).
- [Hoja de datos Intel 8259A](https://www.alldatasheet.com/datasheet-pdf/pdf/66107/INTEL/8259A.html).

Consultar [el runbook A2](../boot/A2_RUNBOOK.md) para pruebas y límites observados.
