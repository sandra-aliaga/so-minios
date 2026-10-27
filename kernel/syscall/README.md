# Llamadas al sistema

B6 implementa el dispatcher conectado al handler de entrada A4/B5. Ofrece Read, Write,
Exit del thread, ProcessId, ThreadId y SystemInfo mediante int 0x80. Los números, errores
y layouts compartidos están en shared/include/minios/user; no se mezclan con BootInfo.

## Fronteras y vida

Core instala Console una vez, con callbacks de entrada/salida acotados. El dispatcher
resuelve el PCB desde ThreadId actual y llama a APIs públicas de process, memory, timer
y consola. No inspecciona tablas privadas, no parsea comandos ni recibe un PCB del usuario.
Read valida el destino completo antes de consumir entrada. Write copia a un buffer kernel
antes de invocar el backend. El proceso permanece vivo por la referencia de su thread.

Las copias rechazan rangos fuera de usuario, páginas no mapeadas y permisos incorrectos.
Máximo 256 bytes por Read/Write; se comprueban argumentos no usados y tamaño de SystemInfo.
Una solicitud inválida devuelve error, sin pánico. Exit solo solicita Stop; la liberación
se realiza después en el coordinador. No termina todo el proceso ni libera recursos vivos.

## Concurrencia y errores

Una CPU, IF=0 durante initialize/dispatch/copias. Los callbacks no esperan, retienen buffers,
habilitan IRQ ni cambian contexto. Console es no bloqueante: prefijo transferido, Again
si falta disponibilidad, Io si falla sin transferir nada. COM1 transfiere bytes crudos,
sin conversión de saltos de línea. Los diagnósticos conservan su API anterior.

## Observación y validación

metrics.hpp ofrece totales y conteos por servicio que conservan IF. rejected_calls cuenta
resultados negativos, incluidos reintentos Again. SystemInfo copia un resumen público de
procesos/threads, páginas, timer y llamadas, sin direcciones privadas. No hay tracing.

Consultar [B6_RUNBOOK.md](../../docs/kernel/B6_RUNBOOK.md) y ADR-013 para el contrato, orden
de validación, errores y límites. Host prueba la lógica con proveedores y compila wrappers;
la variante QEMU syscalls verifica CPL 3, UART, entrada real y errores. A5 implementará la
shell; B6 no incorpora parser, teclado, espera bloqueante, fork, VFS ni loader ELF de usuario.
