# B5: PCB, threads y recursos de usuario

## Contrato y alcance

ADR-012 registra el acuerdo del usuario: proceso dueño de memoria compartida y threads
con ThreadId, estado, contexto y pilas independientes, planificados por RR en una CPU.
No hay conversión implícita entre ProcessId y ThreadId. B5 añade una variante de usuario
integrada al runtime; el overload aislado A4 conserva su demo y sus restricciones.

Se migran juntos process, políticas/runtime, monitor y pruebas B2/B3/J2/B4. Las APIs
antiguas de estado por ProcessId se sustituyen por thread.hpp. El PCB conserva recursos,
conteo de threads y préstamos; no tiene un estado Running agregado. Las políticas reciben
RunnableThread y devuelven ThreadId. `create_task` devuelve ThreadCreateResult y utiliza
un PCB kernel propiedad de esa ejecución. `create_user_task` recibe un PCB de usuario ya
preparado, offset de entrada en su código y callback de prueba.

## Memoria y vida

Cada proceso de usuario tiene su PML4 y mitad baja propias. La mitad alta supervisora
se presta desde el kernel y permanece inmutable/viva; el destructor no la libera.
Código: una página RX en 0x400000. Datos compartidos: una página RW/NX en 0x600000.
Cada slot tiene cuatro páginas RW/NX desde 0x800000 + slot * 0x10000; las páginas anterior
y posterior quedan sin mapear. El thread tiene su RSP propio, pero los threads del mismo
proceso comparten todos estos mapeos. Procesos distintos tienen páginas distintas.

El PCB reserva por adelantado código, datos y de 1 a 8 slots de pila. Los slots se asignan
secuencialmente y no se reciclan durante esa vida del PCB; no se crean threads después
de iniciar run_tasks. Las páginas de pilas de usuario se retienen hasta destruir el PCB.
Las pilas kernel y de privilegios son estáticas, de 16 KiB por thread, con canarios sin
guarda. Capacidad global: 32 PCB y 32 threads; el runtime consume un PCB kernel adicional.
No hay heap, fork, loader ELF de usuario, FPU/SIMD ni soporte SMP.

Crear valida y reserva antes de publicar una unidad ejecutable. La creación fallida
revierte tablas/páginas. `terminate_thread` rechaza contextos Running; el dispatcher
recupera su propia pila y raíz supervisora antes de liberar el descriptor. El PCB queda
vivo mientras haya threads o préstamos retain_process. `terminate_process` devuelve Busy
si quedan referencias o si su CR3 está activo. Después del último thread, release de
préstamos y cambio a supervisor, el llamador destruye explícitamente el PCB.

## Entrada y preempción

UserContext conserva por thread la continuación supervisora, dirección/pila de usuario,
callback, resultado y pila de privilegios. Antes de despachar, arquitectura selecciona
CR3, contexto activo y TSS.RSP0. Una IRQ de usuario guarda su frame en la pila de privilegios
de ese thread; el hook posterior al EOI suspende conservándolo. Al reanudar se restaura
la selección del thread y se vuelve por iretq. El callback int 0x80 mantiene IF=0 y no
puede bloquear, cambiar contexto ni desreferenciar argumentos de usuario sin validarlos.

Stop o un fallo CPL 3 retorna a la continuación kernel del thread. Los fallos de kernel,
NMI, doble fallo y machine check conservan el comportamiento fatal. user_faults cuenta
terminaciones por fallo de usuario, no un contador general de fallos de página. Los
números 10/11/99 usados por esta demo son pruebas privadas, no servicios B6.

## Reproducción y oráculo

Con las dependencias y versiones de formato de CI descritas en SETUP/J3_RUNBOOK:

```sh
make format-check
make test
make lint
prek run --all-files
```

Si las versiones globales difieren, usar las variables CLANG_FORMAT/RUFF y el entorno
local indicados en J3_RUNBOOK. `make test` ejecuta diez suites host, ELF y trece variantes
QEMU; los doce recorridos anteriores se conservan, incluida A4 aislada. Para repetir
solo el nuevo recorrido después de compilar:

```sh
python3 -c 'import runpy,sys; from pathlib import Path; sys.path.insert(0,"scripts"); runpy.run_path("scripts/smoke-qemu.py")["run_case"](Path("build").resolve(),"threads",30)'
```

La carga crea dos procesos con raíces/páginas distintas. Solo el primero ejecuta dos
threads; el segundo conserva sus datos a cero y comprueba separación de recursos por
mapeos distintos. El primer thread escribe un dato compartido y gira sin yield hasta
que el segundo señale. El segundo consulta por llamadas de prueba si terminó el primero.
Se necesitan al menos dos preempciones reales para completar la carga.

El primero incrementa el dato y provoca UD2; el segundo debe seguir ejecutándose,
conservar su valor de pila, observar solo un thread vivo, incrementar el dato a dos y
terminar por Stop. El oráculo exige dos salidas y un user_fault. Mantiene un préstamo al
PCB después de ambas salidas, comprueba Busy, suelta el préstamo y libera ambos procesos.
Las páginas libres/asignadas deben volver exactamente al baseline y CR3 al supervisor.
Los snapshots host y la demo comprueban pilas kernel/privilegio distintas y un espacio
compartido entre los dos ThreadId. El marcador final es:

```text
MINIOS_USER_THREADS_OK processes=2 threads=2 cpl=3 shared=ok isolated=ok stacks=ok preempt=ok fault=local lifetime=ok reclaimed=ok
```

`isolated=ok` comprueba raíces y páginas diferentes y datos no modificados en el proceso
que no se ejecuta; no acredita alternancia de CPU entre procesos de usuario ni una batería
completa de aislamiento adversarial. `fault=local` es UD2 de un thread; A4 conserva sus
siete casos de fallo de permisos/entrada en otra variante. No interpretar estos checks
como shell o dispatcher de servicios terminados.

## Evidencia y observación

El log original de la demo está en `build/smoke/threads/serial.log`; CTest escribe en
`build/Testing/Temporary`. No versionar binarios, logs ni imágenes. Registrar revisión y
versiones al compartirlos. La suite host process_resources comprueba propiedad, referencias,
CR3 activo, pilas/contextos distintos, IDs no convertibles y reversión en cada punto de
agotamiento. No ejecuta instrucciones privilegiadas; QEMU comprueba la ruta real.

B4 selecciona ahora ThreadId, añade ProcessId en cada fila, separa agregados de PCB de
estados de threads y presenta user_faults. MINIOS_PROCESSES informa PCB activos y threads
vivos (incluidos New); MINIOS_STATES cuenta Runnable/Running/Blocked de threads. Las
unidades de páginas/ticks/eventos conservan el contrato de B4. No mezclar esquemas de
versiones distintas en comparaciones.
