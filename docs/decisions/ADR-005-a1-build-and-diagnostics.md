# ADR-005: Compilación y diagnóstico del primer arranque

## Estado

Aceptado durante la implementación de A1. No altera el layout BootInfo v1 ni implementa los paquetes de B.

## Contexto

El contrato ya fijaba ELF64, base virtual alta, HHDM y UEFI. Faltaban un artefacto ejecutable, herramientas reproducibles y evidencia de transferencia. El equipo necesita una ruta de desarrollo pequeña que pueda explicar sin construir todavía un toolchain completo.

## Decisión

Usar GCC nativo en Linux x86-64, C++17 freestanding y GNU Assembly. El linker aplica dirección/segmentos explícitos; se desactiva PIE, excepciones, RTTI, protector de stack, red zone, unwind y SIMD. No se enlazan libc ni libstdc++; runtime.cpp aporta memcpy/memset. La primera ruta verificada es GCC 16.2.1; no se afirma haber probado otros hosts/toolchains.

El kernel fija `-march=x86-64 -mtune=generic` para la CPU `qemu64` del perfil de ejecución.
No debe heredar la ISA predeterminada del compilador del host. En Ubuntu 26.04, GCC 14
emitió `shrx` (BMI2) al compilar el diagnóstico hexadecimal sin ese límite, provocando
una excepción de instrucción inválida antes de completar el arranque. `-mgeneral-regs-only`
excluye SIMD, pero no excluye por sí solo las extensiones de registros generales como BMI2.
Las pruebas host conservan los flags del host; esta restricción solo afecta los targets del kernel.

Fijar Limine 12.9.3 por URL y SHA256, protocolo commit 3a0526b700e356f0eac1b71a77697b3fd1c707a3, base revision 6. Conservar interfaz/licencia originales; descargar binario solo en build. Preparar carpeta EFI y usar el disco FAT virtual de QEMU, con OVMF y TCG sin ventana gráfica. Dejar temporales en build y copiar VARS por ejecución.

El adaptador reserva un bloque temporal para BootInfo, hasta 512 regiones y pila; no introduce el asignador del OS. Opcionales se entregan a cero. Instalar COM1 y diagnóstico fatal mínimo antes de consumir referencias. El logger conecta un sink público, sin dependencia permanente del dispositivo.

Validar mediante test host del contrato, inspección ELF y cuatro ejecuciones QEMU: normal, magic inválido, reserva de mapa inválida y UD2. No tratar un timeout como arranque exitoso. Mantener logs reales fuera de Git.

## Alternativas consideradas

- Construir un compilador cruzado completo antes de la primera prueba retrasa este hito; podrá elegirse si una plataforma lo requiere.
- Generar ISO/FAT persistente requiere herramientas de empaquetado adicionales; el directorio FAT es suficiente para desarrollo.
- Usar solo pruebas host no valida modos de CPU, pila, mapeos ni ejecución real.
- Añadir un logger o un framework de tests grande aumenta el alcance sin ayudar a esta prueba inicial.

## Consecuencias

make kernel/run/smoke/test son operativos para este perfil. El helper de lint analiza C/C++ una vez por archivo (incluidas sus variantes); Assembly se valida al construir y ejecutar. Las pruebas negativas tienen targets separados y no modifican el kernel normal.

La carpeta EFI no es el empaquetado final portable. Windows/WSL, GDB interactivo y loader propio necesitan reproducción posterior. A2 debe ampliar GDT/IDT/IRQ/timer; B mantiene memoria, procesos y planificación. El [runbook](../boot/A1_RUNBOOK.md) identifica responsabilidades, reservas y límites actuales.
