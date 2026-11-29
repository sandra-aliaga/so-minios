# Espacio de usuario

A4 añade la entrada CPL 3 e int 0x80; B5 integra PCB/threads de usuario y B6 integra servicios mínimos. A5 integra la shell C++ CPL 3; A6 añade VFS/RAMFS y servicios de archivos en revisión, con aceptación B7 pendiente. El loader ELF de usuario sigue pendiente.

La shell implementada pertenece a `shell`; consultar su README y A5_RUNBOOK. Los programas educativos controlados pertenecen a `programs/demos`: trabajo de CPU, E/S, contención, presión de memoria, trazas e interbloqueos intencionales.

Los programas deben usar una ABI compartida de llamadas al sistema, documentada explícitamente. Nunca deben incluir headers privados del kernel ni leer sus colas o tablas de procesos. El monitor proporciona observaciones y controles soportados; la shell analiza comandos y presenta resultados.

Antes de implementar, acordar formato de ejecutables, soporte de inicio y ejecución, layout del espacio de usuario, ABI y comunicación de errores. Documentar entradas, resultados esperados, condiciones de terminación y límites de reproducibilidad de cada demo. No asumir garantías de bloqueo del kernel para APIs de usuario que todavía no existen.

## Prueba A4 de CPL 3

`programs/demos/user_entry.S` contiene código relativo a RIP que se copia a un mapeo
User/RX. Comprueba int 0x80, registros y errores controlados con pila User/RW/NX.
Es un payload de prueba sin loader ELF de usuario; no es shell ni servicio B6.
Consultar [A4_RUNBOOK](../docs/kernel/A4_RUNBOOK.md).

## API mínima B6

include/minios/user/calls.hpp ofrece wrappers de usuario para Read/Write, IDs, SystemInfo
y Exit del thread sobre los contratos de shared/include/minios/user. Solo se incluyen
headers compartidos; los wrappers no llaman APIs C++ del kernel. Se manejan longitudes,
resultados negativos, Again y transferencias parciales. La demo programs/demos/syscalls.S
prueba servicios reales e intercambio de entrada con QEMU; A5 consume esa ABI desde la shell embebida.
Consultar docs/kernel/B6_RUNBOOK.md desde la raíz para el contrato completo.

Los wrappers de archivos A6 conservan B6 y publican file_create/read/write/list. El usuario
solo incluye tipos compartidos de fs y APIs de user; nunca el VFS privado. Consultar
[A6_RUNBOOK.md](../docs/kernel/A6_RUNBOOK.md) para longitudes, errores y límites.
