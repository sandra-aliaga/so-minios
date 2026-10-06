# Registro y depuración

A1: logger mínimo implementado, con destino reemplazable y sin heap.

## Propósito

Proporcionar el soporte de registro y depuración de MiniOS.

## Responsabilidades

Una interfaz pequeña de registro con niveles de severidad y destinos de salida reemplazables.

## Fuera de su alcance

Consultas del monitor educativo, control del planificador, implementación de terminal e infraestructura general de trazas.

## API pública

`include/minios/debug/log.hpp` declara niveles e interfaz de registro. set_sink instala una función de salida; core conecta COM1 durante el arranque.

## Dependencias

Futuras interfaces públicas de controladores o arquitectura para la salida. El registro no debe quedar ligado permanentemente a un dispositivo.

## Estado bajo su responsabilidad

Puntero de destino privado; inicialización lo cambia antes de emitir logs. El mensaje se presta durante la llamada.

## Invariantes

Los registros son diagnósticos; no otorgan propiedad sobre el estado de otros subsistemas. Los destinos deben poder reemplazarse.

## Modelo de concurrencia

Solo una CPU e IF=0 en A1. No hay serialización SMP ni garantía para interrupciones anidadas; definirlas antes de ampliar el uso.

## Métricas expuestas

Ninguna todavía. Podrán añadirse contadores de salida descartada si se introduce un búfer acotado.

## Comportamiento ante errores

Un fallo de salida no debe convertir una operación recuperable en pánico. Los fallos fatales corresponden a `core`.

## Cómo ampliar el módulo

Añadir un destino pequeño detrás de la interfaz de registro. Mantener los detalles de dispositivos en arquitectura o controladores.

## Trabajo futuro

Salida serie o de QEMU, filtrado por severidad y registro seguro durante un pánico.
