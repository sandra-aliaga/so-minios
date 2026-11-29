# ADR-016: primer perfil VFS/RAMFS de A6

## Estado

Perfil mínimo aprobado por el usuario el 2026-11-28: lo necesario para demostrar el
comportamiento. Implementación en curso; integración/aceptación final pendiente de B7. Rama feature/vfs-ramfs, sobre A5 integrada en 42315ec8. B7 (#16) continúa
con cambios solicitados; no se elimina su dependencia ni se acepta A6 sin revisarla.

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

La base host es monohilo y documenta el requisito de exclusión externa. Permite avanzar
validación de rutas, almacenamiento, errores y liberación de recursos sin B7. Antes de
integrar el uso concurrente, concretar con B7 corregida el mecanismo de exclusión, el
orden de bloqueos y el punto de suspensión. No copiar su mutex actual ni añadir una
espera activa como sustituto de un mutex bloqueante. No cerrar #17 por pruebas host.

B6 ya ejecuta handlers con IF=0, en una CPU y sin suspender. Ese hecho permite estudiar
operaciones acotadas serializadas, pero no se presenta aquí como eliminación de la
coordinación pendiente con B7. La aceptación final exige resolverla y probar el recorrido
CPL 3/dispatcher/VFS/RAMFS completo.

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

VFS/RAMFS, servicios aditivos y comandos existen en esta rama. Las pruebas host y la
conversación UART se registran en A6_RUNBOOK y la PR. El perfil sigue acotado: no se
presenta como POSIX ni se acepta la dependencia de sincronización por estas demos.
