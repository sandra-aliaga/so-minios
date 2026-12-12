# A6: perfil mínimo VFS/RAMFS

## Estado y aceptación

El usuario aprobó ADR-016 el 2026-11-28 para demostrar comportamiento con el mínimo
necesario. Esta rama implementa VFS/RAMFS, cuatro servicios aditivos, exclusión mediante
el mutex público de B7 (`try_lock_mutex` / `unlock_mutex`, ADR-017) y comandos de usuario
`touch/write/cat/ls`. B7 (#16/PR #38) y B8 (#18/PR #39) ya están integrados en `main`.
J3 sigue pendiente de reproducción por otra integrante.

## Uso reproducible

```sh
make run-shell
```

En la consola COM1 de la VM:

```text
touch /nota
write /nota hola mundo
cat /nota
ls
```

Las dos primeras operaciones responden OK; cat devuelve `hola mundo` y ls muestra
`nota bytes=10`. Si el volumen está vacío, ls muestra `No hay archivos creados.`.
`help` muestra la sintaxis y descripción de cada comando, incluidos los argumentos opcionales.
write reemplaza todo el contenido, no añade al final. `write /nota`
lo deja vacío. Crear un nombre existente falla; escribir/leer uno inexistente también.
Los comandos son sensibles a mayúsculas; separan palabras por espacios/tabs y no admiten
comillas, escapes ni contenido binario desde el editor. El servicio sí maneja bytes binarios.

Una VM nueva empieza sin archivos. Los datos solo viven en RAM; no persisten al reiniciar
ni se escriben en la carpeta ESP. exit termina la shell y devuelve las páginas al supervisor.
La prueba automática arranca VMs independientes; no se afirma una sesión humana realizada.

## Límites y propiedad

Un volumen global en raíz, ocho archivos regulares y 256 bytes de contenido por archivo.
Rutas absolutas /nombre: nombre ASCII de 1..31 caracteres alfanuméricos, punto, guion o
guion bajo. Se rechazan rutas relativas/anidadas, NUL embebido, . y .. completos, espacios
y tamaños excesivos. El nombre es sensible a mayúsculas. No hay directorios adicionales,
borrado, persistencia, permisos ni handles abiertos en este primer perfil aprobado.

VFS valida rutas y expone create/read/write/list; RAMFS conserva metadatos y datos. La
shell no incluye headers privados del kernel. El dispatcher traduce errores y copia buffers;
no analiza comandos. Los tipos compartidos viven en shared/include/minios/fs/types.hpp.

El volumen recibe callbacks Storage y es dueño de cada buffer hasta unmount. Core adapta
el asignador físico público y HHDM: reserva una página de 4096 bytes por archivo y usa
256 bytes de ella. El máximo son ocho páginas (32 KiB reservados para 2 KiB útiles), una
simplificación explícita para evitar un heap nuevo. Metadatos acotados viven en el kernel.
Fallo de asignación no publica el archivo; duplicados/tabla llena no asignan otra página.
Unmount libera cada asignación una sola vez y permite una inicialización nueva vacía.
El proveedor debe vivir al menos hasta unmount. No copiar el volumen ni retener sus buffers.

## ABI aditiva

Se conserva int 0x80, números 0..5 de B6, registros, versión y layout SystemInfo. Cuatro
servicios nuevos usan longitudes explícitas y hasta 256 bytes por transferencia:

| Número | Servicio | Argumentos en orden | Resultado no negativo |
|---|---|---|---|
| 6 | FileCreate | ruta, longitud | 0 al crear archivo vacío |
| 7 | FileRead | ruta, longitud, buffer, capacidad | bytes copiados desde el inicio |
| 8 | FileWrite | ruta, longitud, buffer, tamaño | bytes escritos al reemplazar |
| 9 | FileList | índice, buffer de entrada, tamaño=40 | 1 entrada o 0 al final |

Los demás argumentos son cero. DirectoryEntry contiene name[32] terminado en NUL y
byte_size uint64_t en offset 32: 40 bytes, sin punteros ni padding sin inicializar. List
usa orden de creación, índice 0..8 y devuelve una entrada cero al final. Un índice mayor
es inválido. Read devuelve min(capacidad, tamaño) y cada llamada comienza al principio:
no hay offset/descriptor. Capacidad cero no consume datos. Write vacío es válido.

Antes de mutar se copian la ruta y el payload completos; se validan longitud, todas las
páginas y permisos mediante process. Read/List validan todo el rango de salida solicitado
antes de acceder/copiar. No se retienen direcciones de usuario ni se accede a ellas con
casts directos. Un Fault/TooBig no modifica el archivo anterior. No se amplía la página RX
B5: el linker sigue imponiendo 4096 bytes para toda la shell.

| Error | Valor | Ejemplo |
|---|---|---|
| NotFound | -2 | Leer/escribir nombre inexistente |
| AlreadyExists | -17 | Crear un duplicado |
| NoMemory | -12 | Fallo del proveedor de buffers |
| NoSpace | -28 | Octavo slot ocupado al crear otro archivo |
| InvalidArgument | -22 | Ruta, índice, tamaño de entrada o reservas inválidos |
| TooBig | -7 | Transferencia mayor que 256 bytes |
| Fault | -14 | Buffer de usuario fuera de rango o sin permisos |
| NoDevice | -19 | Volumen no inicializado |
| Again | -11 | Mutex VFS ocupado temporalmente (`WouldBlock` en `try_lock_mutex`) |

No se introducen descriptores de archivo: los descriptores de consola B6 conservan sus
reglas. La ausencia de handles es parte del perfil, no una validación simulada de ellos.

## Exclusión y coordinación B7

Las APIs de VFS/RAMFS requieren exclusión externa y no suspenden. Las pruebas host de
`ramfs` son monohilo y validan el módulo sin acoplarlo a `sync` ni `scheduler`.

En el kernel, `syscall::initialize` crea un `sync::MutexId` mediante la API pública de B7
(ADR-017) y cada servicio de archivos (`FileCreate`, `FileRead`, `FileWrite`, `FileList`)
adquiere ese mutex con `sync::try_lock_mutex` y lo libera con `sync::unlock_mutex` antes
de retornar. Los handlers B6 corren en una CPU con IF=0 y sin suspender: la validación y
copia de buffers de usuario se hace fuera del mutex y, si otro contexto retuviera el
mutex (`WouldBlock`), el servicio retorna `user::Error::Again` sin bloquear ni hacer espera
activa (conforme a `B7_RUNBOOK.md`).

Core inicializa y desmonta el volumen fuera de `run_tasks()`. No hay callbacks que esperen
dentro de una operación de `fs`, ni se admite desmontar con operaciones activas, SMP o
reentrada de callbacks.

## Comprobaciones y evidencia

```sh
make format-check
make test
make lint
prek run --all-files
```

make check construye quince suites host, incluida ramfs. Esta última verifica rutas,
duplicados, datos vacíos/binarios, lectura parcial, reemplazo corto, límites de nombres,
256 bytes, tabla llena, fallo de asignación, reversión, canarios y liberación/reinicio.
La suite dispatcher valida la ABI, reservas, buffers/permisos, límites, fallos sin mutación,
listado, errores, adquisiciones del mutex B7 sin suspender (`block_current` nunca invocado)
y wrappers compilables sin ejecutar int 0x80 en host.

make test ejecuta diecisiete variantes QEMU. El recorrido shell se amplía con comandos de
archivos y valida salidas de operaciones, no solo el eco de entrada. Comienza con ls vacío,
crea/escribe/lee/lista, prueba errores, reemplazo corto/vacío y tabla llena. Se exige el
marcador final MINIOS_SHELL_OK con cero fallos, métricas de sincronización sin waiters
bloqueados y baseline físico recuperado después de unmount. El log original está en
build/smoke/shell/serial.log. Los números de rendimiento no son parte de esta prueba.

La primera compilación local de la shell ocupa 3480 bytes de text/rodata, entrada 0x400000,
con GCC 16.2.1. El linker aplica de nuevo el límite con cada compilador; CI es la evidencia
para GCC 13/14. Los checks y la regresión completa se registran en la PR, separados de la
prueba inicial y de la aceptación concurrente pendiente de B7.
