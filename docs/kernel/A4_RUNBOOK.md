# A4: Entrada en modo usuario y llamadas de prueba

## Reproducción

Desde la raíz, con los requisitos de [SETUP.md](../SETUP.md):

```sh
make format-check
make check
make test
make lint
```

`make check` construye ocho suites host. La suite `user_abi` comprueba layout y valores del
contrato compartido, rango de usuario, direcciones no canónicas y alineación inicial.
La suite de paginación comprueba U/S en todos los niveles, código User/RX, pila User/RW/NX,
rechazo de User en la mitad alta y protección de una hoja supervisora vecina.

`make test` añade la variante `kernel_user_mode` a los diez recorridos anteriores. El log
queda en `build/smoke/user_mode/serial.log`. `make run` conserva la demo PIT normal; la
prueba de usuario se ejecuta como una variante separada, sin procesos/timer concurrentes.

## Programa y ABI

`user/programs/demos/user_entry.S` es código Assembly relativo a RIP copiado a 0x400000.
Usa una pila User/RW/NX de 16 KiB con límites sin mapear; entra en CPL 3 con CS=0x33.
No incluye headers privados del kernel, no ejecuta una shell y no es un loader ELF de usuario.

`int 0x80` usa RAX para el número, RDI/RSI/RDX/R10/R8/R9 para seis argumentos y RAX como
resultado. El handler de prueba suma seis valores, devuelve -38 para un número desconocido
y permite salir de la demo. B6 implementará los servicios reales mediante el callback público.

El programa verifica los registros conservados, RSP, CF y DF después de la primera llamada,
el selector CS y el resultado de la llamada desconocida. La entrada de kernel limpia DF
antes de C++; `iretq` restituye los flags acordados, con IF=1 e IOPL=0. El supervisor comprueba
el resultado y el número de llamadas antes de emitir:

```text
MINIOS_USER_CALL_OK cpl=3 registers=ok flags=ok unknown=ok returned=1
```

## Fallos recuperados

Se ejecutan perfiles nuevos, con la misma pila de privilegios y retorno al mismo supervisor:

| Prueba | Vector | Error | Dirección CR2 esperada |
|---|---:|---:|---|
| Lectura de página cero | 14 | 4 | 0 |
| Lectura de imagen supervisora | 14 | 5 | 0xffffffff80000000 |
| Escritura en código RX | 14 | 7 | 0x400000 |
| Ejecución de pila NX | 14 | 21 | 0x803ff0 |
| Instrucción CLI en CPL 3 | 13 | 0 | No aplica |
| Instrucción UD2 | 6 | 0 | No aplica |
| RSP no canónico al pedir retorno | 13 sintetizado | 0 | No aplica |

El último caso se rechaza antes de ejecutar el callback y antes de `iretq`; no se atribuye
a una excepción física #GP. Cada perfil debe devolver motivo Fault y CS de usuario. El
contador de llamadas no cambia durante los fallos y el kernel continúa hasta escribir:

```text
MINIOS_USER_FAULT_OK null=ok supervisor=ok readonly=ok nx=ok privileged=ok ud2=ok bad_stack=ok kernel_alive=1
```

Las variantes antiguas de UD2, #GP, NMI por software y fallo de página continúan mostrando
su diagnóstico fatal cuando el origen es kernel. El caso NMI por software no demuestra
una NMI física ni recuperación de NMI.

## Límites

Una CPU, OVMF, q35/TCG, qemu64 y 256 MiB. Pila de privilegios estática de 16 KiB con canarios,
sin guarda; código y pila de usuario con mapeos fijos y páginas asignadas por todo el arranque.
A4 no crea PCB/threads de usuario, no conecta su ejecución a J2 ni implementa los servicios
B6. [ADR-010](../decisions/ADR-010-user-entry-and-call-abi.md) explica propiedad, IF y retorno.
