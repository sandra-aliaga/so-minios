# ADR-010: Entrada de usuario y ABI inicial por int 0x80

## Estado

`int 0x80` y el contrato de registros fueron aprobados explícitamente por el usuario
el 2026-10-22 para A4 / issue #12. Implementación para revisión; B5/B6 ampliarán recursos
y servicios. No cambia BootInfo v1 ni convierte los handlers de prueba en servicios reales.

## Alcance y dependencias

A4 demuestra un programa Assembly en CPL 3, llamadas de ida/vuelta al kernel y fallos
locales de usuario que devuelven el control al supervisor. Mantiene las variantes J2 y
el arranque normal. El perfil de usuario es aislado de las tareas J2: una CPU, sin timer
concurrente ni integración de procesos/threads de usuario. Esa conexión corresponde a B5.
El programa se copia como un bloque de código relativo a RIP; no se añade loader ELF de
usuario, libc ni asignación de procesos completa. El payload no incluye headers privados.

## Elección de la entrada

Usar una puerta de interrupción DPL 3 en el vector 0x80 y retorno `iretq`. Aprovecha IDT,
TSS y el modelo de frames existente. `syscall/sysret` exigiría otra preparación de entrada,
pilas y retorno y se pospone; no se mezcla silenciosamente con esta ABI.

`shared/include/minios/user/syscall_abi.hpp` define la versión 1 y la petición por valor.
Número en RAX; argumentos en RDI, RSI, RDX, R10, R8 y R9; resultado de 64 bits en RAX.
Se conservan los demás registros generales, RSP y flags aritméticos/DF. El kernel limpia
DF al entrar a C++, devuelve IF=1 e IOPL=0 y elimina NT, VM y TF antes de `iretq`.
Los números de los servicios reales quedan para B6; las operaciones 0/1 de la demo
solo suman argumentos y detienen la prueba. La llamada desconocida de prueba devuelve
`kUnsupportedCall` (-38). No se afirma compatibilidad con una ABI externa completa.

El callback público recibe `CallRequest` inmutable y devuelve valor y acción Resume/Stop.
No recibe un PCB ni un frame mutable, no desreferencia punteros de usuario y se ejecuta
con IF=0: no espera, habilita IRQ ni cambia contexto. B6 conectará su dispatcher mediante
este callback y deberá validar punteros y buffers antes de acceder a memoria de usuario.
Assembly conserva/restaura registros; la semántica de los números no vive en Assembly.

## Segmentos y pila de privilegios

Se conservan selectores kernel 0x08/0x10 y TSS 0x18. GDT añade datos de usuario 0x2b y
código de usuario 0x33. La IDT tiene 256 entradas; las excepciones e IRQ previas conservan
sus vectores y el gate 0x80 usa DPL 3. TSS.RSP0 apunta durante `run_user` a una pila de
privilegios estática propia de arquitectura de 16 KiB. Tiene canarios, sin página de guarda;
IST de NMI y doble fallo permanecen independientes. No se libera ninguna pila activa.

`run_user` exige IF=0, tablas activas adecuadas, IRQ inicializadas y ausencia de timer o
tareas concurrentes. Valida entrada/pila iniciales en la mitad baja canónica, sin página
cero y con RSP inicial alineado a 16 bytes. La entrada es Assembly crudo sin dirección de
retorno: termina por callback Stop o fallo. Guarda la continuación del llamador antes de
`iretq`, activa CPL 3 con IF=1 e IOPL=0 y limpia los registros generales iniciales.

Las entradas de llamada y excepción usan TSS.RSP0 y guardan los 15 registros generales,
vector/error y frame largo de CPU. Stop o un fallo de usuario vuelve a la pila del llamador,
restaura sus registros preservados y segmentos de kernel y deja IF=0. RSP0 y el callback
se desconectan al terminar; se permite repetir la demo, pero un intento anidado devuelve
Busy. La pila y los frames de usuario nunca se interpretan como contexto cooperativo J2.

## Permisos y propiedad de memoria

`PagePermissions.user` se añade al final, con valor por defecto false para los consumidores
existentes. El mapeador propaga U/S en los ancestros y conserva la protección de las hojas
supervisoras vecinas. `translate` informa el permiso de usuario efectivo a través de todos
los niveles. Se rechazan mapeos User en la mitad alta y se conserva la prohibición W+X.

Core construye los mapeos de la demo antes de activar las tablas, respetando el contrato de
`PageTables`. Código en 0x400000, una página User/RX; pila de cuatro páginas User/RW/NX desde
0x800000 a 0x803fff. Los extremos quedan sin mapear. La imagen de kernel y HHDM conservan
permisos Supervisor. Las páginas de la demo permanecen asignadas durante todo el arranque;
no existe aún un protocolo de creación/destrucción de espacios de usuario. B5 deberá definir
su propiedad y liberación antes de conectar estos recursos a descriptores de procesos.

## Fallos y límites de recuperación

Antes de volver de una llamada se valida que RIP/RSP sigan en el rango de usuario; esto evita
que un RSP no canónico provoque un fallo de `iretq` en modo kernel. Ese caso se devuelve
como fallo de usuario sin invocar el callback. Los errores de entrada y reentrada tienen
resultados explícitos. El resultado incluye vector, error, CR2 en fallo de página, RIP y CS.

Una excepción originada con CPL 3 y un perfil activo termina la ejecución de prueba y vuelve
al supervisor. Los fallos de kernel siguen pasando por el diagnóstico fatal existente;
no se recuperan errores de kernel simplemente porque haya una demo de usuario activa.
NMI y doble fallo mantienen sus IST y la política fatal del kernel; machine check
también permanece fatal aunque interrumpa código de usuario. Esta recuperación no
sustituye la futura notificación/terminación de un proceso de usuario en B5/B6.

## Evidencia y trabajo posterior

[El runbook A4](../kernel/A4_RUNBOOK.md) documenta permisos, errores y marcadores reales.
Las pruebas host cubren rango/alineación, layout de ABI y U/S efectivo. QEMU demuestra
CPL 3, preservación de registros/CF/DF, llamada desconocida y recuperación de acceso nulo,
memoria supervisora, escritura en código RX, ejecución de pila NX, CLI, UD2 y RSP no canónico.
La regresión conserva los diez recorridos anteriores y distingue fallos de usuario de los
fallos fatales del kernel. No acredita SMP, FPU/SIMD, servicios de B6, shell ni loader propio.

## Evolución B5

El overload `run_user(instruction, stack_top, handler)` conserva el perfil aislado A4
con pila de privilegios estática y sin timer concurrente. ADR-012 añade `run_user(UserContext&)`
para el coordinador B5, con continuación, callback, resultado y pila de privilegios por
thread, selección de TSS.RSP0 y raíz por despacho. No usar el overload A4 como atajo para
threads concurrentes. La ABI int 0x80 y las restricciones del callback permanecen iguales;
los servicios y la validación de punteros pertenecen a B6.
