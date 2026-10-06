# ADR-003: Separación de política y mecanismo

## Estado

Aceptado.

## Contexto

MiniOS debe comparar políticas de planificación y memoria conservando gestión de estado y hardware comprensibles y estables.

## Decisión

Separar el mecanismo del planificador de la política intercambiable. El gestor de procesos posee sus estados; el mecanismo coordina candidatos, despacho y estadísticas; la política elige un candidato mediante un contrato acotado. Preparar FCFS, Round Robin y Lottery sin implementarlos en la fase 0. Aplicar el mismo principio al reemplazo opcional de páginas FIFO y CLOCK cuando resulte útil.

## Alternativas consideradas

Repetir selección y cambio de contexto en cada política duplica código delicado para la corrección. Un framework genérico grande añade complejidad sin beneficio educativo. Una política fija impide comparaciones controladas.

## Consecuencias

Las políticas pueden comprobarse sin hardware. Antes de implementar deben definirse colas, eventos de procesos, concurrencia, métricas y cambio seguro durante la ejecución. Las APIs de observación devuelven instantáneas y las de control solicitan cambios; ninguna permite acceso directo del monitor a colas.
