# ADR-012: propiedad de procesos y ejecución de threads

## Estado

Propuesto para B5 (#13), pendiente de acuerdo antes de modificar las APIs compartidas.
Base de código: `9daedc4`. No es una implementación ni acredita threads de usuario.

## Problema

B2/J2 usa ProcessId como unidad ejecutable y reúne descriptor, estado, contexto y pila.
B5 exige distinguir recursos compartidos del PCB frente a estado y pilas por thread.
A4 no se puede conectar directamente al runtime: `run_user` prohíbe timer concurrente,
posee estado global y usa una pila de privilegios única. Renombrar un ID no resuelve esto.

## Propuesta de alcance a acordar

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

## Punto pendiente

Confirmar este alcance de integración de usuario antes de sustituir los contratos de
ADR-009/010. Si se decide dividir B5, documentar por separado el primer cambio de modelo
y la integración CPL 3 pendiente; no aceptar B5 completo solo por pruebas host.
