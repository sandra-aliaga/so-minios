# Comunicación entre procesos

Fase 0: solo existe la base del repositorio. No hay implementación ejecutable.

## Propósito

Preparar la comunicación entre procesos de MiniOS.

## Responsabilidades

Tuberías y colas de mensajes; evaluar memoria compartida más adelante.

## Fuera de su alcance

Propiedad del ciclo de vida de procesos, políticas de planificación o integración directa con la shell.

## API pública

Todavía no existe una API de IPC; las futuras declaraciones pertenecen a `include/minios/ipc`.

## Dependencias

Futuras interfaces públicas de bloqueo y despertar de procesos, sincronización y asignación de memoria.

## Estado bajo su responsabilidad

Futuros extremos de comunicación, búferes de mensajes, relaciones de espera y contadores.

## Invariantes

Propiedad y vida útil explícitas de los extremos. Respetar límites de capacidad. Los procesos despertados vuelven a comprobar disponibilidad.

## Modelo de concurrencia

Definir bloqueos de extremos, orden con proceso/sincronización, uso desde IRQ, obligaciones del llamador, carreras de cierre y operaciones con o sin espera.

## Métricas expuestas

Ninguna todavía. Las futuras instantáneas mostrarán cantidad de extremos, uso de búferes y tareas bloqueadas.

## Comportamiento ante errores

Extremos cerrados, identificadores inválidos, capacidad agotada y fallos de asignación requieren resultados recuperables.

## Cómo ampliar el módulo

Empezar con un mecanismo y documentar ciclo de vida y semántica para el usuario antes de añadir alternativas.

## Trabajo futuro

Tuberías, colas acotadas, pruebas de cierre y despertar, y evaluación posterior de memoria compartida.
