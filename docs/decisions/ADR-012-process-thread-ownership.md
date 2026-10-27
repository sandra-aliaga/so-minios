# ADR-012: propiedad de procesos y ejecución de threads

## Estado

Aceptado por el usuario para B5 (#13): proceso dueño de memoria compartida, ThreadId
planificable con contexto/pilas propios e integración de dos threads de usuario en una CPU.
La aprobación se recibió el 2026-10-24 (America/Lima); integrada mediante PR #35 (`cbab9e2`).
Base de código: `9daedc4`. La rama incluye implementación y validación de threads de usuario; su aceptación se registró al integrar B5.

## Problema

B2/J2 usa ProcessId como unidad ejecutable y reúne descriptor, estado, contexto y pila.
B5 exige distinguir recursos compartidos del PCB frente a estado y pilas por thread.
A4 no se puede conectar directamente al runtime: `run_user` prohíbe timer concurrente,
posee estado global y usa una pila de privilegios única. Renombrar un ID no resuelve esto.

## Alcance acordado

1. ProcessId y ThreadId serán tipos diferentes sin conversión implícita. El PCB posee
   recursos y referencia al espacio de direcciones; cada thread referencia su proceso.
2. El estado planificable, orden ejecutable, contexto y pilas pertenecen al thread.
   Round Robin, bloqueos, plazos y runtime seleccionan ThreadId. No se derivan estados
   de proceso sumando estados de threads sin definir su significado.
3. Un proceso puede tener varios threads. Sus recursos de memoria se mantienen vivos
   mientras haya threads o préstamos explícitos. Terminar el proceso con referencias
   vivas devuelve un error; no destruye recursos compartidos por sorpresa.
4. Para el primer perfil de usuario, el proceso posee su espacio de direcciones y las
   páginas de código/datos; los threads comparten esos mapeos y tienen pilas de usuario
   y de kernel propias. Arquitectura controla CR3, entrada/retorno y TSS.RSP0 por thread.
5. Se sustituye el estado único de entrada A4 por un contrato de contexto de usuario
   asociado al thread, con recuperación de fallos y retorno IRQ sin reutilizar pilas
   ajenas. No se habilita el nuevo perfil hasta probar esta ruta en QEMU.
6. El perfil sigue limitado a una CPU, capacidades fijas y sin FPU/SIMD, fork ni loader
   ELF de usuario. Las demos usan programas integrados. Los servicios reales de usuario
   quedan en B6; los handlers de prueba no se presentan como syscalls terminadas.

## Consumidores y verificación prevista

Process define creación/liberación y errores; memory posee recursos/mapeos mediante
servicios de arquitectura. Scheduler consume ThreadId y no modifica tablas privadas.
Monitor separa filas de procesos y threads, con unidades documentadas. Demos y pruebas
B2/B3/J2/B4 se migran juntas sin alias silenciosos entre los dos IDs.

Primero se comprobarán capacidad, reversión de creación fallida, IDs incompatibles,
préstamos y liberación diferida. Después se conservarán cooperación/preempción de kernel
y se añadirá una demo CPL 3 con dos threads de un proceso: recursos compartidos,
pilas/contextos distintos y supervivencia del segundo al terminar el primero. Al terminar
ambos y liberar préstamos, las páginas deben volver al baseline, desde la pila del
coordinador y con el espacio a liberar inactivo. No liberar una pila Running ni un CR3 activo.

## Seguimiento

La implementación debe sustituir de forma coordinada los contratos de ADR-009/010 y
probar la integración CPL 3 en QEMU; no aceptar B5 completo solo por pruebas host.

## Implementación y límites del perfil

`ProcessId`/`ThreadId` son agregados sin inicialización global dinámica, incompatibles
entre sí. PCB y tabla de threads son privadas y separadas. Se migran consumidores B2/B3,
J2 y B4 juntos; no hay alias que permita pasar un ProcessId al planificador.

El PCB usa UserAddressSpace con raíz propia y mitad alta supervisora prestada. Se reservan
código, datos y todos los rangos de pila (1..8 slots) antes de crear threads. Los slots se
consumen sin reutilización hasta destruir el PCB. Las páginas de pilas de usuario, aunque
asignadas a threads distintos, se retienen como recursos del proceso hasta su destrucción.
Los threads tienen además pila kernel y de privilegios estáticas propias, con canarios.

Arquitectura selecciona UserContext por thread, conservando su continuación supervisora,
resultado, callback y TSS.RSP0 al suspender/reanudar por IRQ. El callback no bloquea ni
cambia contexto. El overload aislado A4 conserva su contrato sin timer concurrente.
El dispatcher selecciona CR3 antes de ejecutar y vuelve al supervisor antes de liberar.
Los fallos CPL 3 terminan el thread activo; NMI/doble fallo/machine check y fallos de
kernel siguen siendo fatales. El runtime registra user_faults aparte de sus salidas.

La liberación del PCB es explícita después de terminar threads y préstamos. Discard
rechaza un CR3 activo y no libera tablas altas prestadas. La suite de recursos prueba
reversión en cada punto de agotamiento. B5_RUNBOOK documenta la demo QEMU y sus límites.
