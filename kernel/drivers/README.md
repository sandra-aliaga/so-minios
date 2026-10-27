# Controladores

A1: salida serie COM1 implementada; A2 añade timer observable; teclado y entrada de consola siguen pendientes.

## Propósito

Preparar los controladores de dispositivos de MiniOS.

## Responsabilidades

Salida de terminal/framebuffer, entrada de teclado e interfaces de temporizador.

## Fuera de su alcance

Algoritmos de planificación, comandos de shell y detalles de hardware innecesarios en módulos superiores.

## API pública

terminal/include/minios/drivers/serial.hpp publica inicialización, escritura y números. COM1 usa sondeo acotado y no asigna memoria. B4 añade `serial::try_write`: devuelve
false ante argumento nulo, falta de inicialización o timeout y puede dejar salida parcial.
`write` conserva el comportamiento previo de descartar el resto. El llamador serializa
el dispositivo; la demo B4 imprime con IF=0 al terminar tareas. Futuros dispositivos
tendrán sus propias interfaces.

## Dependencias

Futuro acceso público al hardware desde `arch/x86_64` y servicios acotados de `core`/`debug` cuando estén justificados.

## Estado bajo su responsabilidad

Futura configuración de dispositivos, búferes acotados y estado usado desde interrupciones.

## Invariantes

Los detalles de PIT/APIC, puertos y registros permanecen detrás de interfaces de arquitectura. El planificador recibe eventos mediante una abstracción de temporizador.

## Modelo de concurrencia

Cada controlador debe documentar acceso desde tareas e interrupciones, protección de búferes, orden de bloqueos, enmascaramiento de IRQ, obligaciones del llamador y esperas.

## Métricas expuestas

Ninguna todavía. Las futuras instantáneas podrán mostrar ticks, eventos de entrada y datos descartados.

## Comportamiento ante errores

Hardware no soportado y fallos de inicialización requieren resultados explícitos. La política de arranque decide si el dispositivo es esencial.

## Cómo ampliar el módulo

Mantener cada dispositivo en `terminal`, `keyboard` o `timer`; publicar solo las operaciones necesarias para sus consumidores.

## Trabajo futuro

Salida de terminal, búfer de entrada, selección de temporizador e integración de interrupciones.

## Transferencias B6

serial::read_bytes/write_bytes transfieren buffers crudos mediante un sondeo por byte,
sin espera ni traducción CR/LF, con IF=0 y una CPU. Transfer comunica cantidad y fallo;
se admite prefijo parcial o cero por falta de disponibilidad. El dispatcher B6 limita
longitudes y traduce cero a Again/Io. La API diagnóstica de cadenas conserva su comportamiento.
