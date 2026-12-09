# ADR-013: servicios mínimos mediante int 0x80

## Estado

Aceptado e integrado en B6 mediante PR #36 (`bd8a678`), sobre A4/B5 integradas en `cbab9e2`.
No cambia BootInfo ni la entrada de registros/retorno de ADR-010/012.

## Decisión

Publicar seis servicios mínimos: Read, Write, Exit del thread, ProcessId, ThreadId y
SystemInfo. Los números, errores y estructura compartida viven bajo shared/include;
los wrappers de usuario no incluyen headers del kernel. No se publican los números
privados de las demos como servicios ni se promete POSIX completo.

El handler de B5 se conecta al dispatcher genérico. Este obtiene el propietario desde
el thread actual y usa APIs públicas de process/memory/consola. Las copias validan todas
las páginas y permisos antes de modificar destinos o consumir entrada. Máximo 256 bytes
por transferencia, buffers kernel temporales y errores explícitos ante argumentos inválidos.
SystemInfo es una copia de 112 bytes sin punteros ni direcciones de kernel.

Los callbacks existentes no pueden bloquear ni cambiar contexto. Por ello la consola
se implementa como transferencias crudas no bloqueantes de COM1: retorna prefijo, Again
o Io, sin esperar UART con IRQ suspendidas. El usuario reintenta con IF=1 y PIT operativo.
Exit solicita Stop únicamente para el thread actual; el runtime conserva la propiedad
de transiciones y liberación. El PCB mantiene el protocolo de referencias de B5.

Core instala el backend una vez; sus callbacks consumen buffers temporales sin retenerlos.
Las métricas globales y por servicio cuentan llamadas y errores reales, incluido Again,
con desbordamiento modular. No se añade tracing ni estadísticas por proceso.

## Consecuencias y límites

A5 puede implementar una shell embebida con consola, IDs, estado y salida. Edición de
línea, teclado, parser, creación/wait de procesos y servicios de archivos quedan fuera
de B6. La interfaz permite adaptar otro backend en su inicialización, no sustituye los
servicios por funciones C++ llamadas desde usuario. Una CPU e IF=0 durante el handler;
no soporte SMP ni espera bloqueante. ABI y errores exactos están en
[B6_RUNBOOK.md](../kernel/B6_RUNBOOK.md).

Host valida copias/despacho y compila los wrappers sin ejecutarlos. QEMU prueba los seis
servicios desde CPL 3, incluida una entrada serial enviada por el runner después de que
el usuario pruebe el estado vacío y solicite entrada. Se conserva la regresión previa.
