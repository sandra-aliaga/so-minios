# ADR-011: instantáneas acotadas de ejecución

## Estado

Aceptado e integrado en B4 mediante PR #33 (`9daedc4`), sobre las precondiciones de una CPU de ADR-007/009.

## Contexto

B4 necesita observar la ejecución J2 sin acoplar el monitor a PCB privados ni imprimir
mientras el estado puede cambiar. Las APIs actuales de procesos, planificación y memoria
requieren serialización con IF=0; no hay soporte SMP.

## Decisión

El monitor ofrece una captura compuesta por valor, con hasta 32 IDs elegidos por el
llamador y agregados públicos de procesos, selección, ejecución, timer y memoria física.
Deshabilita IRQ durante toda la copia y restaura IF. No lee tablas privadas, asigna,
espera ni hace salida. No admite escritores desde NMI. Los IDs inválidos/duplicados
producen error sin publicar una copia parcial. Esto concreta coherencia en el perfil
existente; no introduce un protocolo SMP ni cambia el ciclo de vida de procesos.

La presentación recibe la copia y un callback de salida que consume texto temporal.
Devuelve errores explícitos y admite salida parcial. COM1 añade `try_write` con resultado
booleano y el mismo sondeo acotado; los consumidores previos conservan `write`. La demo
serializa la salida con IF=0, después de terminar tareas, sin retener la captura crítica.

## Consecuencias

La instantánea es histórica después de restaurar IF; los agregados pueden incluir tareas
no seleccionadas. La latencia de IRQ durante la captura está acotada por capacidades
fijas, pero no se ha medido en tiempo de pared. Las tareas terminadas ya no tienen fila.
La demo usa reboot para reiniciar todas las fuentes y deltas de baseline para páginas y
selecciones. No se exponen servicios al usuario ni métricas todavía declarativas.

Para SMP o captura desde NMI se debe sustituir este contrato de exclusión antes de usar
la API. El esquema, unidades, errores y procedimiento están en
[B4_OBSERVATION.md](../experiments/B4_OBSERVATION.md).
