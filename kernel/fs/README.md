# Sistema de archivos virtual

A6 implementa el perfil mínimo aprobado en ADR-016: un volumen RAMFS en raíz de ocho
archivos de hasta 256 bytes. `kernel/fs` conserva su contrato puro con exclusión externa,
y `kernel/syscall` protege sus servicios de archivos mediante el mutex público de B7
(`try_lock_mutex` / `unlock_mutex`, IF=0 no bloqueante, ADR-017).

## Fronteras

include/minios/fs/vfs.hpp publica create/read/write/list e inicialización/desmontaje.
vfs valida rutas; ramfs mantiene los buffers y metadatos. Los límites y DirectoryEntry
viven en shared/include/minios/fs/types.hpp. No hay análisis de comandos, punteros de
usuario ni hardware en fs. El dispatcher valida/copía; la shell analiza y presenta.

## Propiedad y concurrencia

Storage entrega buffers de al menos 256 bytes. El volumen los posee hasta unmount;
core conecta memoria pública y reserva una página por archivo. El proveedor vive hasta
el desmontaje. Las operaciones requieren exclusión externa, no suspenden ni retienen
buffers del llamador. No copiar el volumen ni desmontarlo con operaciones activas.
Desde espacio de usuario, `syscall` serializa el acceso en una CPU (IF=0) adquiriendo el
mutex VFS con `sync::try_lock_mutex` y retornando `Again` ante contención.

## Semántica y errores

Rutas absolutas /nombre, ASCII alfanumérico o . _ -, 1..31 caracteres de nombre; se
rechazan . y .., NUL y rutas anidadas. Crear rechaza duplicados. Write reemplaza todo el
contenido; read empieza al principio y copia hasta la capacidad. List usa orden de creación.
Errores de ruta, inexistencia, duplicado, tabla llena, memoria y tamaño son recuperables;
un error conserva el estado previo. No hay handles, borrado ni directorios adicionales.
RAMFS no persiste tras reiniciar. Unmount libera recursos y un volumen nuevo está vacío.

## Validación y uso

make check incluye la suite ramfs con fallos de memoria y recuperación. make test añade
el recorrido real CPL 3/UART a la shell. make run-shell permite touch/write/cat/ls.
Consultar [A6_RUNBOOK.md](../../docs/kernel/A6_RUNBOOK.md) y
[ADR-016](../../docs/decisions/ADR-016-vfs-ramfs-profile.md) para contrato y límites.
