# Espacio de usuario

A4 añade una demo Assembly en CPL 3 y una ABI inicial int 0x80. El cargador de ejecutables, procesos completos, servicios y shell siguen pendientes.

La futura shell pertenece a `shell`. Los programas educativos controlados pertenecen a `programs/demos`: trabajo de CPU, E/S, contención, presión de memoria, trazas e interbloqueos intencionales.

Los programas deben usar una ABI compartida de llamadas al sistema, documentada explícitamente. Nunca deben incluir headers privados del kernel ni leer sus colas o tablas de procesos. El monitor proporciona observaciones y controles soportados; la shell analiza comandos y presenta resultados.

Antes de implementar, acordar formato de ejecutables, soporte de inicio y ejecución, layout del espacio de usuario, ABI y comunicación de errores. Documentar entradas, resultados esperados, condiciones de terminación y límites de reproducibilidad de cada demo. No asumir garantías de bloqueo del kernel para APIs de usuario que todavía no existen.

## Prueba A4 de CPL 3

`programs/demos/user_entry.S` contiene código relativo a RIP que se copia a un mapeo
User/RX. Comprueba int 0x80, registros y errores controlados con pila User/RW/NX.
Es un payload de prueba sin loader ELF de usuario; no es shell ni servicio B6.
Consultar [A4_RUNBOOK](../docs/kernel/A4_RUNBOOK.md).
