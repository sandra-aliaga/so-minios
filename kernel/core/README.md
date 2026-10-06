# Núcleo e inicialización del kernel

Fase 0: solo existe la base del repositorio. No hay implementación ejecutable.

## Propósito

Coordinar los fundamentos del kernel monolítico modular de MiniOS.

## Responsabilidades

Entrada al kernel, orden de inicialización, manejo centralizado de pánico y configuración sencilla en tiempo de compilación.

## Fuera de su alcance

Código de registros de hardware, algoritmos del planificador, estructuras privadas de procesos y colecciones de utilidades sin relación.

## API pública

`include/minios/core/panic.hpp` declara pánico y comprobación de invariantes; `config.hpp` contiene valores iniciales de configuración. No forman un kernel arrancable.

## Dependencias

Contrato compartido `BootInfo` e interfaces acotadas de arquitectura, depuración e inicialización de subsistemas a medida que se introduzcan.

## Estado bajo su responsabilidad

Futura fase de inicialización y estado global del kernel expresamente justificado. La configuración es un conjunto de constantes.

## Invariantes

Inicializar dependencias antes que consumidores. Centralizar los fallos irrecuperables y distinguir valores de configuración de resultados medidos.

## Modelo de concurrencia

El arranque comienza con una única secuencia de entrada. El inicio de SMP, la reentrada del pánico, las interrupciones y las reglas de espera requieren contratos explícitos.

## Métricas expuestas

Ninguna todavía. Más adelante podrá observarse el progreso de inicialización sin exponer estado mutable.

## Comportamiento ante errores

Las solicitudes recuperables devuelven errores documentados. Los fallos de inicialización y las invariantes rotas pueden provocar pánico; su implementación aún no existe.

## Cómo ampliar el módulo

Añadir solo fundamentos necesarios para varios módulos, con responsable y orden de inicialización documentados. Evitar colecciones del tipo `common.hpp`.

## Trabajo futuro

Entrada de arranque, inicialización ordenada, salida de diagnóstico para pánico y validación de configuración.
