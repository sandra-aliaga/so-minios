# A3: Contextos cooperativos de kernel

## Alcance

Implementa el contrato aceptado de [ADR-008](../decisions/ADR-008-runtime-interfaces.md).
La variante `kernel_context` ejecuta dos entradas de kernel en pilas estáticas independientes
de 16 KiB, con el mismo espacio de direcciones y con IF=0 y DF=0. El dispatcher conserva
su pila propia. No utiliza todavía los descriptores B2 ni la selección B3; J2 conectará
esos módulos. No demuestra preempción ni procesos de usuario.

## Mecanismo

`prepare_context` valida argumentos, alineación de 16 bytes, capacidad mínima de 4 KiB y
desbordamiento antes de construir el frame inicial. La pila es prestada y el descriptor
debe estar fuera de ella. El mínimo no garantiza capacidad para cualquier función.

El frame inicial ocupa 64 bytes: r15, r14, r13, r12, rbp, rbx, continuación y retorno
fatal. Los offsets tienen aserciones en C++. `switch_context` guarda los seis registros
preservados por System V y RSP; la continuación queda en la pila. El trampolín comprueba
la alineación, llama a la entrada con su argumento y, cuando retorna, llama a `on_exit`.
Si este último retorna, UD2 activa el diagnóstico fatal existente.

La salida de cada tarea regresa al dispatcher antes de darla por terminada. Las pilas
estáticas permanecen vivas durante toda la demo; no se libera una pila activa. Los
canarios detectan alteraciones en sus extremos, pero no son páginas de guarda.
No cambiar de contexto con bloqueos adquiridos. El cambio cooperativo no sustituye
un frame de IRQ ni habilita interrupciones; el callback PIT de A2 no cambia.

## Reproducción

Desde la raíz, con los requisitos de [SETUP.md](../SETUP.md):

```sh
make format-check
make check
make test
make lint
```

`make check` ejecuta seis suites host. La nueva suite prueba preparación válida y
rechazo de argumentos, alineación, capacidad y desbordamiento sin ejecutar instrucciones
privilegiadas. `make test` añade ELF y ocho recorridos QEMU, incluido `context`.
El log de esta variante queda en `build/smoke/context/serial.log`.

La demo alterna ocho cesiones por tarea. Cada reanudación comprueba patrones distintos
en rbx, rbp y r12–r15, una variable local, IF/DF y pertenencia de RSP a la pila de la tarea.
Después del último retorno ambas entradas terminan normalmente y su callback vuelve al
dispatcher, que comprueba canarios y conteos antes de escribir:

```text
MINIOS_CONTEXT_OK tasks=2 turns=16 dispatches=18 registers=ok if=0 df=0 stack=ok returned=2
```

Los 18 despachos son nueve entradas a cada contexto: ocho rondas de cesión y una
entrada final que termina la tarea;
no son la métrica `context_switches` de B3. Esta evidencia corresponde a una CPU y a
cooperación explícita. Los siete recorridos anteriores siguen comprobando memoria,
PIT y fallos controlados de manera independiente.
