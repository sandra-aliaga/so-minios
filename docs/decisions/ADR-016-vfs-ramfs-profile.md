# ADR-016: primer perfil VFS/RAMFS de A6

## Estado

Perfil mínimo aprobado por el usuario el 2026-11-28. Rama `feature/vfs-ramfs` (PR #49)
actualizada sobre `main` tras integrar B7 (PR #38, ADR-017), B8 (PR #39) y D2/D3.
El dispatcher de llamadas protege el acceso a VFS mediante el mutex público de B7 en
modo no bloqueante (`try_lock_mutex` con IF=0).

## Problema

A6 (#17) pide crear, escribir, leer y listar archivos reales desde la shell. Al comenzar
no existía API VFS ni heap general. La consola y los buffers de B6 ya están acotados a 256 bytes,
y la imagen de usuario B5/A5 tiene una página RX. El diseño debe poder probarse sin
la implementación incorrecta de espera de B7 ni introducir una ABI POSIX especulativa.

## Perfil mínimo aprobado

- Un volumen RAMFS montado en la raíz, con ocho archivos regulares de hasta 256 bytes.
  Los datos se pierden al reiniciar. No hay directorios adicionales, disco, permisos,
  enlaces, borrado ni descriptores de archivo abiertos en este primer perfil.
- Rutas absolutas /nombre, nombre ASCII de 1..31 caracteres alfanuméricos o . _ -.
  Se rechazan . y .., NUL embebido, rutas relativas, componentes anidados y nombres
  excesivos. No se normalizan silenciosamente rutas inválidas.
- Crear crea un archivo vacío y rechaza duplicados. Escribir reemplaza todo su contenido,
  sin cambiar nombre ni crear implícitamente; admite un archivo vacío. Leer devuelve el
  contenido disponible hasta la capacidad solicitada. Listar enumera nombre y tamaño
  en orden de creación, una entrada por índice; distingue fin de listado de errores.
- Errores definidos: no inicializado, ruta/argumento inválido, inexistente, duplicado,
  tabla llena, datos excesivos y fallo del proveedor de memoria. Una operación fallida
  no publica un archivo ni destruye contenido previo. No se exponen punteros privados.
- RAMFS es dueña de sus buffers; recibe callbacks de asignación/liberación conectados
  por core con memoria pública. Sin heap propio ni llamadas a arquitectura desde fs.
  El volumen conserva sus archivos hasta desmontar; desmontar libera todos los buffers.
  No hay referencias/handles retenidos por procesos en este perfil.
- VFS valida rutas y ofrece operaciones pequeñas; RAMFS almacena datos en un módulo
  separado. La shell solo analiza/presenta; syscall valida/copía buffers completos.
- Cuatro servicios adicionales, preservando los números 0..5 de B6: FileCreate,
  FileRead, FileWrite y FileList. Longitudes explícitas y transferencias de hasta 256 bytes;
  flags/argumentos reservados deben ser cero. Se asignan números 6..9 en ese orden.
  DirectoryEntry comparte nombre ASCII terminado en NUL de 32 bytes y tamaño uint64_t
  en offset 32; son 40 bytes totales sin punteros. Los límites/layout están en shared.
- Comandos implementados: touch /nombre, write /nombre texto, cat /nombre y ls. Se mantienen
  los siete comandos A5 y sus límites. No ampliar silenciosamente la página RX si el
  ejecutable excede 4096 bytes: medir y revisar el perfil antes de integrar.

## Concurrencia y dependencia B7

Las APIs de VFS/RAMFS siguen siendo puras y exigen exclusión externa; las pruebas host
`ramfs` prueban almacenamiento, rutas, límites y reversión de memoria sin arrastrar
dependencias de `sync` ni `scheduler`.

Tras la integración de B7 (PR #38, ADR-017), `kernel/syscall/src/dispatch.cpp` crea un
`sync::MutexId` al inicializar el dispatcher y protege cada operación VFS (`FileCreate`,
`FileRead`, `FileWrite` y `FileList`) con `sync::try_lock_mutex` y `sync::unlock_mutex`,
respetando el perfil no bloqueante con IF=0 de B6 y `B7_RUNBOOK.md`. Las validaciones y
copias de memoria de usuario ocurren fuera de la sección crítica del mutex; ante
contención (`WouldBlock`), el servicio devuelve `user::Error::Again` sin suspender ni
hacer espera activa. No se afirma soporte SMP ni bloqueo dentro de handlers `int 0x80`.

## Validación prevista

1. Host: rutas, duplicados, lectura/escritura/listado, vacío/binario, reemplazo por datos
   más cortos, límites, agotamiento e inyección de fallo de memoria con reversión.
2. Recursos: desmontar retorna al baseline, reinicialización explícita y rechazo de uso
   antes de inicializar; el proveedor vive más que el volumen.
3. Después del acuerdo de ABI: punteros/permisos, desbordamientos, reservas, errores y
   comportamiento de copia sin mutar archivos ante un buffer inválido.
4. Después de resolver B7: comandos reales desde CPL 3 en QEMU, datos/letras verificadas,
   errores recuperables y liberación; restaurar la regresión completa A5 y anteriores.

## Estado de implementación

VFS/RAMFS, servicios aditivos, exclusión mediante el mutex público de B7 (`try_lock_mutex`)
y comandos `touch/write/cat/ls` están implementados en `feature/vfs-ramfs` (PR #49). Las
pruebas host y la conversación UART se registran en `A6_RUNBOOK.md` y la PR. El perfil
sigue acotado: no se presenta como POSIX, persistente ni SMP.
