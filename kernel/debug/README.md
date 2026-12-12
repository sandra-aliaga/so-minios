# Registro y depuración

A1: logger mínimo implementado, con destino reemplazable y sin heap.

## Propósito

Proporcionar el soporte de registro y depuración de MiniOS.

## Responsabilidades

Una interfaz pequeña de registro con niveles de severidad, destinos de salida reemplazables y helpers de formato ANSI clásico para la salida diagnóstica del kernel.

## Fuera de su alcance

Consultas del monitor educativo, control del planificador, implementación de terminal e infraestructura general de trazas.

## API pública

- `include/minios/debug/style.hpp` centraliza en `minios::debug::style` los códigos ANSI clásicos de terminal (`kReset`, `kBold`, `kDim`, `kRed`, `kGreen`, `kYellow`, `kBlue`, `kCyan`, `kBoldRed`, `kBoldGreen`, `kBoldYellow`, `kBoldBlue`, `kBoldCyan`) para evitar literales de escape dispersos en otros módulos del kernel.
- `include/minios/debug/log.hpp` declara `LogLevel`, `LogSink`, `set_sink` y `log`, además de los helpers modulares sobre el destino activo:
  - `write_styled(ansi_code, text)`: emite texto con un código de `style.hpp` y restablece el color con `kReset`.
  - `write_section(title)` y `write_subsection(title)`: emiten encabezados principales en cian negrita y subsecciones en negrita.
  - `write_ok_prefix()` y `write_ok(message)`: emiten la etiqueta `OK` en verde clásico sin corchetes.
  - `log(level, message)`: antepone el nivel de severidad coloreado sin corchetes (`INFO`, `WARN`, `ERROR`, `FATAL`, etc.).

`core` conecta COM1 mediante `set_sink` durante el arranque. Los marcadores de prueba `MINIOS_*` y las líneas de contrato se emiten sin estilo ANSI para mantener coincidencia exacta en los scripts de verificación.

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
