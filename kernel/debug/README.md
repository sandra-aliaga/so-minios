# Registro y depuración

Fase 0: solo existe la base del repositorio. No hay implementación ejecutable.

## Propósito

Proporcionar el soporte de registro y depuración de MiniOS.

## Responsabilidades

Una interfaz pequeña de registro con niveles de severidad y destinos de salida reemplazables.

## Fuera de su alcance

Consultas del monitor educativo, control del planificador, implementación de terminal e infraestructura general de trazas.

## API pública

`include/minios/debug/log.hpp` declara niveles e interfaz de registro. No existe implementación ni destino de salida.

## Dependencias

Futuras interfaces públicas de controladores o arquitectura para la salida. El registro no debe quedar ligado permanentemente a un dispositivo.

## Estado bajo su responsabilidad

Futura configuración de destinos y estado de salida acotado, privados de este módulo.

## Invariantes

Los registros son diagnósticos; no otorgan propiedad sobre el estado de otros subsistemas. Los destinos deben poder reemplazarse.

## Modelo de concurrencia

Definir serialización, recursión, seguridad ante interrupciones, bloqueos del llamador y posibilidad de espera antes de implementar.

## Métricas expuestas

Ninguna todavía. Podrán añadirse contadores de salida descartada si se introduce un búfer acotado.

## Comportamiento ante errores

Un fallo de salida no debe convertir una operación recuperable en pánico. Los fallos fatales corresponden a `core`.

## Cómo ampliar el módulo

Añadir un destino pequeño detrás de la interfaz de registro. Mantener los detalles de dispositivos en arquitectura o controladores.

## Trabajo futuro

Salida serie o de QEMU, filtrado por severidad y registro seguro durante un pánico.
