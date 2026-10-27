# B6: servicios mínimos de usuario

## Alcance y ABI publicada

La entrada sigue siendo int 0x80 de ADR-010 y el contexto por thread de ADR-012.
RAX contiene número/resultado; RDI, RSI, RDX, R10, R8 y R9 contienen argumentos.
Los identificadores de servicios están en `shared/include/minios/user/service_numbers.h`,
compartidos por C++ y Assembly. `services.hpp` define errores y el layout de SystemInfo;
BootInfo no cambia. Los números privados de las demos A4/B5 no son estos servicios.

| Número | Servicio | Argumentos usados | Resultado correcto |
|---|---|---|---|
| 0 | Read | descriptor, dirección, longitud | Bytes leídos (puede ser parcial) |
| 1 | Write | descriptor, dirección, longitud | Bytes escritos (puede ser parcial) |
| 2 | Exit | código de 64 bits | Termina solo el thread actual, sin retornar a usuario |
| 3 | ProcessId | ninguno | ID del PCB propietario actual |
| 4 | ThreadId | ninguno | ID del thread actual |
| 5 | SystemInfo | dirección, tamaño exacto | 0 y estructura copiada al usuario |

Los argumentos no usados deben ser cero. Read admite descriptor 0; Write admite 1 y 2,
ambos destinados a COM1. No hay tabla de archivos, POSIX completo, creación/wait de
procesos, señales ni cierre de descriptores. A5 puede usar consola, IDs, resumen del
sistema y salida del thread para su shell embebida. El parser y los comandos quedan
para A5. No se añade una shell de kernel como sustituto.

Los resultados ordinarios son int64: 0 o positivos en éxito y negativos en error.
Si un ID monotónico excediera INT64_MAX, se devuelve Overflow, no un ID negativo.
Exit admite cualquier código uint64; es un valor de terminación y no se cuenta como
error aunque tenga el bit alto. Stop retorna al supervisor de ese thread y el runtime
hace las transiciones/liberación desde su pila. El PCB sigue el ciclo de vida B5.

## Errores y validación

| Valor | Error | Situación |
|---|---|---|
| -3 | NoContext | No hay thread Running de un PCB de usuario |
| -5 | Io | Fallo del backend o cantidad devuelta imposible |
| -7 | TooBig | Read/Write supera 256 bytes |
| -9 | BadDescriptor | Descriptor no soportado por ese servicio |
| -11 | Again | Consola sin entrada o sin espacio de salida en ese instante |
| -14 | Fault | Rango no canónico, nulo no vacío, supervisor, sin mapear o no escribible |
| -19 | NoDevice | Dispatcher aún no inicializado |
| -22 | InvalidArgument | Argumentos reservados no cero o tamaño SystemInfo distinto |
| -38 | Unsupported | Número de servicio desconocido |
| -75 | Overflow | ID no representable como resultado positivo int64 |

Orden: se cuenta la llamada, se comprueba el número, inicialización y contexto actual,
y se validan argumentos reservados. Para Read/Write se comprueban descriptor, límite de
longitud y rango, en ese orden. Una longitud cero con descriptor válido devuelve 0 sin
acceder al puntero ni al dispositivo; admite dirección cero. SystemInfo exige exactamente
112 bytes. Si varios argumentos son inválidos, manda el primer error de este orden.

La copia pertenece a memory/process: se valida el rango completo y cada hoja User,
incluida la siguiente página cuando se cruza un límite; copiar hacia usuario requiere
además Writable. Se comprueba longitud frente al límite canónico antes de sumar,
evitando overflow. Las copias usan páginas físicas mediante el proveedor del proceso;
no se desreferencian direcciones virtuales del usuario desde el dispatcher. Rechazar un
rango no modifica parcialmente el destino. El proceso permanece retenido por el thread.

Read valida todo el destino antes de consumir un byte de entrada. Write copia primero
a un buffer kernel acotado; el backend nunca recibe un puntero de usuario. Cada llamada
transfiere como máximo 256 bytes. Los callbacks del backend consumen sus buffers durante
la llamada, no los retienen y no esperan ni cambian contexto. Un resultado mayor que la
capacidad produce Io sin copiar fuera del buffer. No hay pánico por solicitudes inválidas.

## Consola y concurrencia

Una CPU, IF=0 durante el handler. Read/Write son no bloqueantes: COM1 sondea una vez por
byte, sin el bucle de espera de la salida diagnóstica. Se transfieren bytes crudos, también
NUL; no se añade terminación ni conversión CR/LF. Un prefijo transferido es éxito parcial,
aunque el dispositivo falle después; el siguiente intento puede devolver Io. Si no se
transfirió nada se devuelve Again o Io según disponibilidad/fallo. Un byte RX con error
de línea se descarta si está disponible para permitir recuperación, y se informa Io.

El usuario maneja Again y cantidades parciales. Reintentar ocurre en CPL 3 con IF=1,
donde PIT puede preemptar; el kernel no duerme ni gira esperando UART dentro del handler.
No hay espera bloqueante, cola de entrada, teclado ni edición de línea; A5 debe decidir
su presentación/entrada sobre esta interfaz. `serial::write` diagnóstico conserva su
semántica anterior de sondeo acotado y CR/LF; solo los servicios usan read_bytes/write_bytes.

Core instala Console y asigna syscall::dispatch como handler de sus tareas de usuario.
initialize se admite una sola vez, antes de publicar tareas, y reinicia contadores.
Las operaciones de copia y despacho exigen una CPU e IF=0. No hay sincronización SMP;
NMI no debe modificar estos datos. No se modifica el contrato de retorno de arquitectura.

## Métricas y SystemInfo

SyscallMetrics cuenta total_calls y rejected_calls. Rejected cuenta cualquier resultado
negativo, incluidos Again e Io; no significa exclusivamente un argumento malicioso.
Los números conocidos tienen llamadas/errores por servicio; desconocidos solo cuentan
en los totales. Los contadores uint64 son modulares, globales desde initialize y no se
reinician al consultar. Las instantáneas públicas de métricas conservan IF. No hay tracing
ni contadores por proceso en esta versión.

SystemInfo tiene 14 campos uint64 (112 bytes): versión ABI, tamaño, PCB activos, threads
vivos (incluye New), Runnable/Running/Blocked, páginas totales/libres/asignadas, ticks,
frecuencia solicitada del timer y llamadas/errores. Su captura es coherente en el handler
con IRQ suspendidas. Incluye la llamada SystemInfo actual en total_calls. No contiene
CR3, direcciones físicas, PCB, callbacks ni punteros privados. Cambiar este layout exige
actualizar el contrato y sus consumidores, no copiar más bytes a una estructura antigua.

`user/include/minios/user/calls.hpp` ofrece wrappers x86-64 que solo incluyen contratos
compartidos. Se compilan con un target separado sin headers del kernel; no se ejecutan
en host. La demo QEMU usa Assembly y los mismos números compartidos para verificar la
entrada real. La compilación de wrappers no se presenta como ejecución de código C++
de usuario ni como loader ELF implementado.

## Reproducción y evidencia

Con las dependencias/versiones de formato de SETUP y CI:

```sh
make format-check
make test
make lint
prek run --all-files
```

make test construye once suites host, el objeto de comprobación de wrappers, ELF y
catorce variantes QEMU. El nuevo recorrido syscalls conecta stdin de QEMU a un pipe:
el programa de usuario prueba primero Again por entrada vacía y emite
MINIOS_SYSCALL_INPUT_READY mediante Write. Solo entonces el runner escribe una Z real
en el puerto serie. El programa debe leerla con Read, rechazar un destino RX sin consumir
entrada, emitir MINIOS_SYSCALL_USER_OK y terminar por Exit. Core exige salida sin fallo,
contadores de servicios/errores y recuperación del baseline de páginas. Marcador final:

```text
MINIOS_SYSCALL_OK services=6 cpl=3 read=real write=real buffers=ok errors=ok exit=ok reclaimed=ok
```

La demo también prueba IDs, SystemInfo, número desconocido, argumentos reservados,
descriptor inválido, límite de longitud, NULL, puntero supervisor y cruce a página no
mapeada. Si una comprobación falla, el programa provoca UD2 y el oráculo rechaza su salida.
No se fabrica entrada ni se da por correcta una transcripción. Para repetir solo esta
variante después de compilar:

```sh
python3 -c 'import runpy,sys; from pathlib import Path; sys.path.insert(0,"scripts"); runpy.run_path("scripts/smoke-qemu.py")["run_case"](Path("build").resolve(),"syscalls",30)'
```

La suite host syscall_dispatch usa procesos, páginas, transiciones y métricas reales de
sus módulos con proveedores de memoria/consola y contexto/IF/reloj modelados. Comprueba
rangos de dos páginas, permisos, ausencia de copias parciales al rechazar, preservación
de entrada, NUL, transferencias parciales, errores de dispositivo/proveedor, contexto
actual, datos separados entre procesos, Exit y contadores. QEMU comprueba los servicios
con UART/entrada/CPL 3 reales. Los logs originales quedan bajo build/smoke/syscalls y
build/Testing/Temporary; no versionar binarios, imágenes ni logs.

J3 continúa pendiente de reproducción por otra integrante. Este hito B6 no la sustituye.
