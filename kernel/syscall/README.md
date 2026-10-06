# Llamadas al sistema

Fase 0: solo existe la base del repositorio. No hay implementación ejecutable.

## Propósito

Establecer las llamadas al sistema de MiniOS.

## Responsabilidades

Frontera usuario/kernel, tabla de despacho, identificadores, validación de argumentos, estadísticas y trazas opcionales.

## Fuera de su alcance

Analizar comandos de la shell, implementar algoritmos del planificador o duplicar otros subsistemas.

## API pública

`include/minios/syscall/metrics.hpp` define `SyscallMetrics`. No hay números de llamadas, ABI de usuario, despachador ni trazas implementadas.

## Dependencias

Futura entrada de excepciones de arquitectura e interfaces públicas de proceso, memoria, archivos, IPC y monitor según necesidad.

## Estado bajo su responsabilidad

Futura tabla de despacho, estadísticas por proceso y configuración acotada de trazas.

## Invariantes

Validar punteros y argumentos de usuario antes de acceder. El usuario usa una ABI compartida, no headers privados. Las trazas no pueden omitir validación.

## Modelo de concurrencia

Definir reentrada del despachador, protección de búferes de trazas, estado por CPU, IRQ, bloqueos del llamador y llamadas que pueden esperar antes de implementar.

## Métricas expuestas

`SyscallMetrics` declara contadores de actividad; las instantáneas por proceso y flujos de trazas son APIs futuras.

## Comportamiento ante errores

Números de llamada y solicitudes inválidas devuelven errores documentados; normalmente no provocan pánico. Las invariantes rotas siguen las reglas de `core`.

## Cómo ampliar el módulo

Documentar ABI, validación y errores de cada llamada; despachar al subsistema responsable mediante su API pública.

## Trabajo futuro

Decisión de ABI, despachador, argumentos validados, contadores por proceso y trazas acotadas.
