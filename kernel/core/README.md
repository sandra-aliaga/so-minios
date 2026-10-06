# Núcleo e inicialización del kernel

A1 implementado: entrada validada, diagnóstico y pánico; todavía no se inicializan los subsistemas del OS.

## Propósito

Coordinar los fundamentos del kernel monolítico modular de MiniOS.

## Responsabilidades

Entrada al kernel, orden de inicialización, manejo centralizado de pánico y configuración sencilla en tiempo de compilación.

## Fuera de su alcance

Código de registros de hardware, algoritmos del planificador, estructuras privadas de procesos y colecciones de utilidades sin relación.

## API pública

`include/minios/core/panic.hpp` declara pánico y comprobación de invariantes; `config.hpp` contiene valores iniciales de configuración. boot.hpp y boot_validation.hpp delimitan inicialización temprana y validación; kernel_entry se ejecuta en el primer arranque.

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

Las solicitudes recuperables devuelven errores documentados. Los fallos de inicialización y las invariantes rotas pueden provocar pánico; panic registra y detiene la CPU; no retorna.

## Cómo ampliar el módulo

Añadir solo fundamentos necesarios para varios módulos, con responsable y orden de inicialización documentados. Evitar colecciones del tipo `common.hpp`.

## Trabajo futuro

Inicialización de memoria/procesos y posteriores capas, sin convertir core en un módulo de algoritmos de B.

## Reproducir A1

Ver [el runbook](../../docs/boot/A1_RUNBOOK.md). Los datos se validan antes de asignaciones del OS; runtime.cpp solo aporta memcpy/memset para el compilador freestanding. La CPU se detiene después del marcador de arranque.
