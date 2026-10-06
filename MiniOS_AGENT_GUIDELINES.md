# Guías de inicialización e ingeniería del repositorio MiniOS

## 1. Propósito

Este documento conserva la guía inicial de ingeniería, arquitectura, repositorio, documentación y colaboración de **MiniOS**, un proyecto universitario de sistemas operativos.

La tarea de inicialización ya está completada. Para trabajar en el proyecto, usar las reglas actuales de [AGENTS.md](AGENTS.md), [CONTRIBUTING.md](CONTRIBUTING.md), [estado actual](docs/CURRENT_STATE.md), [planificación](docs/planning.md) y [ADRs](docs/decisions/README.md). Las instrucciones siguientes describen el alcance inicial y no impiden avanzar a fases posteriores cuando se solicite. El contrato de arranque vigente está en docs/boot y ADR-004.

Varios estudiantes y agentes de programación mantendrán el repositorio. Por ello, el proyecto debe ser comprensible y mantenible primero para las personas, en lugar de estar optimizado únicamente para código generado por IA.

La tarea inicial del agente que recibe este documento es crear la estructura del repositorio, la documentación fundamental, los archivos de configuración, las interfaces públicas mínimas y las pautas de colaboración necesarias para el desarrollo paralelo.

**Todavía no implementes el sistema operativo.**

El primer objetivo es establecer una base limpia, explícita y bien documentada para que varios desarrolladores y agentes puedan trabajar de manera independiente sin crear supuestos incompatibles.

---

# 2. Contexto del proyecto

MiniOS es un sistema operativo educativo inspirado conceptualmente en xv6 del MIT, pero **no es una bifurcación y no debe copiar el código fuente de xv6**.

El proyecto debe conservar las fortalezas educativas de xv6:

- subsistemas pequeños y comprensibles;
- interacción clara entre el espacio de usuario y el espacio del kernel;
- conceptos de sistemas operativos visibles;
- mecanismos simples apropiados para experimentar;
- código que pueda explicarse durante una defensa oral.

MiniOS ampliará esa filosofía haciendo observable el comportamiento del kernel y permitiendo cambiar o comparar determinadas políticas del kernel durante la ejecución.

Características principales:

- Arquitectura de CPU objetivo: **x86-64**
- Entorno principal de desarrollo: **QEMU**
- Lenguajes principales de implementación: **C++ y ensamblador**
- Arquitectura del kernel: **kernel monolítico modular**
- Interfaz de usuario: **terminal / shell**
- Objetivo educativo: mostrar y comparar el comportamiento interno del sistema operativo
- Modelo principal de referencia: **filosofía educativa de xv6**
- Implementación propia: sí
- Copia del código fuente de xv6: prohibida

---

# 3. Arquitectura de alto nivel

La arquitectura objetivo es conceptualmente:

```text
                         MiniOS

                           |
          +----------------+----------------+
          |                                 |
  Cargador de arranque                    Kernel
   equipo independiente             kernel monolítico modular
          |                                 |
          +------------ BootInfo -----------+
                                            |
                    +-----------------------+----------------------+
                    |                       |                      |
                 Procesos                Memoria              Sistema de archivos
                    |                       |                      |
               Planificador           Paginación / heap          VFS
                    |
              Sincronización

                                            |
                                      Monitor educativo
                                            |
                                           Shell
```

El kernel debe seguir siendo modular aunque sea monolítico.

Las siguientes responsabilidades son independientes:

- cargador de arranque;
- soporte de hardware específico de la arquitectura;
- núcleo del kernel;
- gestión de procesos;
- planificación;
- gestión de memoria;
- sincronización;
- IPC;
- sistemas de archivos;
- llamadas al sistema;
- controladores;
- soporte para interbloqueos;
- monitoreo educativo;
- shell y programas de demostración en espacio de usuario.

---

# 4. Independencia del cargador de arranque y el kernel

Dos integrantes del equipo trabajarán en el cargador de arranque y los demás en el sistema operativo.

Estos esfuerzos **no deben bloquearse mutuamente**.

El kernel no debe depender directamente de un cargador de arranque específico.

Durante el desarrollo inicial, **se puede usar Limine como cargador de arranque temporal o de respaldo**.

Se puede desarrollar un cargador de arranque UEFI propio en paralelo.

Ambas rutas de arranque deben converger finalmente en un contrato de arranque compartido.

Conceptualmente:

```text
Ruta de desarrollo:

Limine
   |
Adaptador
   |
BootInfo
   |
Kernel
```

```text
Ruta propia:

Cargador de arranque UEFI propio
   |
BootInfo
   |
Kernel
```

El kernel debe depender únicamente del contrato `BootInfo` acordado y del estado de máquina documentado.

---

# 5. Contrato BootInfo

Crea una interfaz mínima de arranque compartida en:

```text
shared/include/minios/boot/
```

La interfaz inicial puede reservar espacio para:

- mapa de memoria física;
- información del framebuffer;
- información ACPI / RSDP;
- identificación del cargador de arranque;
- línea de comandos o indicadores de arranque opcionales.

No agregues complejidad especulativa.

El contrato debe documentar:

- qué garantiza el cargador de arranque antes de entrar al kernel;
- qué modo de CPU espera el kernel;
- qué estado tiene la pila;
- si la paginación ya está activa;
- qué regiones de memoria están reservadas;
- propiedad y vida útil de los punteros contenidos en `BootInfo`;
- qué campos son opcionales.

Crea la documentación en:

```text
docs/boot/
```

Como mínimo:

```text
docs/boot/boot_protocol.md
docs/boot/bootloader_kernel_contract.md
```

El segundo archivo debe permitir que otro estudiante y otro agente de programación implementen el cargador de arranque sin necesitar contexto oculto de conversaciones anteriores.

---

# 6. Estructura del repositorio

Crea aproximadamente la siguiente estructura del repositorio.

Solo se permiten ajustes menores cuando mejoren la claridad arquitectónica.

```text
MiniOS/
|
├── boot/
│   ├── custom/
│   │   ├── include/
│   │   ├── src/
│   │   └── README.md
│   |
│   └── limine/
│       └── README.md
|
├── shared/
│   └── include/
│       └── minios/
│           └── boot/
│
├── kernel/
│   |
│   ├── arch/
│   │   └── x86_64/
│   │       ├── include/
│   │       ├── src/
│   │       │   ├── cpu/
│   │       │   ├── gdt/
│   │       │   ├── interrupts/
│   │       │   ├── paging/
│   │       │   └── boot/
│   │       └── README.md
│   |
│   ├── core/
│   │   ├── include/
│   │   ├── src/
│   │   └── README.md
│   |
│   ├── debug/
│   │   ├── include/
│   │   ├── src/
│   │   └── README.md
│   |
│   ├── process/
│   │   ├── include/
│   │   ├── src/
│   │   └── README.md
│   |
│   ├── scheduler/
│   │   ├── include/
│   │   │   └── minios/
│   │   │       └── scheduler/
│   │   ├── src/
│   │   │   └── policies/
│   │   └── README.md
│   |
│   ├── sync/
│   │   ├── include/
│   │   ├── src/
│   │   └── README.md
│   |
│   ├── memory/
│   │   ├── physical/
│   │   ├── virtual/
│   │   ├── heap/
│   │   ├── replacement/
│   │   └── README.md
│   |
│   ├── syscall/
│   │   ├── include/
│   │   ├── src/
│   │   └── README.md
│   |
│   ├── ipc/
│   │   ├── include/
│   │   ├── src/
│   │   └── README.md
│   |
│   ├── fs/
│   │   ├── vfs/
│   │   ├── ramfs/
│   │   └── README.md
│   |
│   ├── drivers/
│   │   ├── terminal/
│   │   ├── keyboard/
│   │   ├── timer/
│   │   └── README.md
│   |
│   ├── deadlock/
│   │   ├── include/
│   │   ├── src/
│   │   └── README.md
│   |
│   └── monitor/
│       ├── include/
│       ├── src/
│       │   └── commands/
│       └── README.md
|
├── user/
│   ├── shell/
│   └── programs/
│       └── demos/
|
├── tests/
│   ├── scheduler/
│   ├── memory/
│   ├── sync/
│   ├── syscall/
│   └── integration/
|
├── benchmarks/
│   ├── scheduler/
│   ├── memory/
│   └── synchronization/
|
├── docs/
│   ├── architecture/
│   ├── boot/
│   ├── kernel/
│   ├── experiments/
│   ├── decisions/
│   ├── CODE_REVIEW_CHECKLIST.md
│   └── TEAM.md
|
├── scripts/
│   ├── run-qemu.sh
│   ├── debug-qemu.sh
│   └── build-image.sh
|
├── third_party/
|
├── .clang-format
├── .clang-tidy
├── .gitignore
├── CONTRIBUTING.md
├── CMakeLists.txt
├── Makefile
├── linker.ld
└── README.md
```

No crees archivos grandes de implementación únicamente para llenar este árbol.

---

# 7. Subsistemas del kernel

El kernel debe estar preparado para los siguientes subsistemas.

## 7.1 Núcleo

Responsabilidades:

- entrada al kernel;
- orden de inicialización;
- infraestructura de panic y assert;
- tipos fundamentales compartidos por el kernel cuando se justifiquen;
- secuencia de arranque de alto nivel.

El módulo del núcleo no debe convertirse en un depósito de utilidades sin relación.

---

## 7.2 Capa específica de la arquitectura

Todo el código específico de x86-64 debe permanecer en:

```text
kernel/arch/x86_64/
```

Ejemplos:

- registros de control;
- GDT;
- IDT;
- rutinas iniciales de interrupciones y excepciones;
- operaciones de paginación específicas de la arquitectura;
- instrucciones de CPU;
- cambio de contexto de bajo nivel;
- E/S por puertos;
- lógica de transición de arranque específica de la arquitectura.

Los módulos genéricos como el planificador, VFS, monitor y gestión de procesos no deben contener detalles de implementación de x86-64 de bajo nivel, salvo que sea inevitable y se documente explícitamente.

---

## 7.3 Gestor de procesos

Prepara el subsistema de procesos para:

- PCB / descriptor de proceso;
- tabla de procesos;
- estados de proceso;
- creación de procesos;
- terminación de procesos;
- bloqueo y despertar;
- relaciones padre/hijo si se implementan;
- metadatos de contexto;
- estadísticas de uso de recursos.

El gestor de procesos y el planificador son módulos separados.

El gestor de procesos es dueño del estado de los procesos.

El planificador decide qué proceso listo debe ejecutarse a continuación.

---

## 7.4 Planificador

La planificación es una de las principales áreas de experimentación educativa.

Separa:

- mecanismo de planificación;
- política de planificación.

Políticas iniciales deseadas:

- FCFS;
- Round Robin;
- planificación por lotería.

Estructura conceptual sugerida:

```text
scheduler/
├── include/
│   └── minios/scheduler/
│       ├── scheduler.hpp
│       └── scheduler_policy.hpp
├── src/
│   ├── scheduler.cpp
│   └── policies/
│       ├── fcfs.cpp
│       ├── round_robin.cpp
│       └── lottery.cpp
└── README.md
```

La arquitectura debería admitir en el futuro comandos como:

```text
scheduler list
scheduler current
scheduler set fcfs
scheduler set rr
scheduler set lottery
```

No implementes el planificador completo durante la inicialización del repositorio.

Crea únicamente la estructura y la interfaz mínima necesarias para establecer el límite del módulo.

---

# 8. Sincronización

Crea un módulo de sincronización preparado para:

- mutex;
- semáforo;
- bloqueo de lectores y escritores.

Estos no son algoritmos intercambiables para resolver exactamente el mismo problema.

La documentación debe explicar sus casos de uso previstos y sus diferencias.

El monitor educativo debería mostrar en el futuro estadísticas relevantes como:

- adquisiciones de bloqueos;
- hilos o procesos bloqueados;
- contención;
- lectores activos;
- escritores en espera;
- tiempo de espera cuando sea viable.

---

# 9. Gestión de memoria

Prepara el subsistema de memoria para:

- gestor de memoria física;
- memoria virtual / paginación;
- heap del kernel;
- manejo de fallos de página;
- experimentos opcionales de reemplazo de páginas.

Categorías conceptuales sugeridas:

```text
memory/
├── physical/
├── virtual/
├── heap/
└── replacement/
```

Posibles políticas educativas:

- FIFO;
- CLOCK / segunda oportunidad;
- posteriormente, LRU aproximado de manera opcional.

No las implementes ahora.

Diseña el repositorio de modo que se pueda cambiar la política de reemplazo sin reescribir código de memoria virtual ajeno a ella.

---

# 10. Llamadas al sistema

Prepara:

```text
kernel/syscall/
```

para:

- despachador de llamadas al sistema;
- tabla de llamadas al sistema;
- identificadores de llamadas al sistema;
- validación de argumentos;
- estadísticas de llamadas al sistema;
- seguimiento de llamadas al sistema.

El monitor debería mostrar posteriormente:

- conteos de llamadas al sistema;
- actividad de llamadas al sistema por proceso;
- flujos de trazas para procesos seleccionados.

Evita acoplar el seguimiento directamente al código de la shell.

---

# 11. IPC

Prepara:

```text
kernel/ipc/
```

para futuras implementaciones como:

- tuberías;
- buzones o colas de mensajes;
- posiblemente memoria compartida más adelante.

No las implementes todas durante la inicialización.

---

# 12. Sistema de archivos

Prepara una separación de tipo VFS:

```text
kernel/fs/
├── vfs/
└── ramfs/
```

VFS debería definir las operaciones comunes del sistema de archivos.

RAMFS puede ser la primera implementación concreta.

No intentes implementar un sistema de archivos de disco complejo durante la inicialización.

---

# 13. Controladores

Prepara áreas de controladores separadas para:

- terminal/framebuffer;
- teclado;
- temporizador.

Los controladores deberían exponer interfaces acotadas.

Los módulos de mayor nivel no deben conocer detalles innecesarios del hardware.

Por ejemplo, el planificador puede depender de una abstracción del temporizador, pero no debería contener directamente lógica de registros PIT/APIC.

---

# 14. Interbloqueos

Prepara:

```text
kernel/deadlock/
```

para:

- detección;
- prevención;
- representación del grafo de recursos;
- estadísticas;
- visualización en el monitor.

El sistema educativo debería admitir en el futuro demostraciones reproducibles de interbloqueo.

Posibles comandos futuros:

```text
deadlocks
deadlock demo
deadlock detect
```

No implementes algoritmos complejos ahora.

---

# 15. Monitor educativo

El monitor educativo es una característica principal del proyecto.

No consiste simplemente en imprimir mensajes de depuración.

Su propósito es hacer visible y comparable el comportamiento del kernel mientras el sistema se ejecuta.

El monitor debería mostrar en el futuro información como:

- procesos en ejecución;
- información del PCB;
- política del planificador;
- estadísticas de planificación;
- uso de memoria;
- fallos de página;
- llamadas al sistema;
- bloqueos;
- tareas bloqueadas;
- estado de IPC;
- interbloqueos;
- resultados de pruebas de rendimiento.

Posibles comandos:

```text
ps
pcb <pid>
mem
memmap <pid>
scheduler
scheduler list
scheduler set <policy>
syscalls
trace <pid>
locks
deadlocks
ipc
benchmark scheduler
```

El monitor **no** debe acceder directamente a estructuras internas privadas.

Cada subsistema debe exponer una API pequeña de observabilidad de solo lectura.

Ejemplos:

```text
SchedulerMetrics
MemoryMetrics
ProcessMetrics
SyscallMetrics
SyncMetrics
```

Distingue tres conceptos:

```text
API de observación
    -> leer métricas/estado

API de control
    -> solicitar cambios admitidos

Implementación interna
    -> privada
```

Ejemplo:

```text
monitor -> scheduler_get_metrics()
monitor -> scheduler_set_policy(...)
el monitor NO debe modificar directamente las colas del planificador
```

Esta regla es fundamental.

---

# 16. Pruebas de rendimiento y experimentos

El proyecto debería admitir comparaciones controladas.

Ejemplos de planificación:

- tiempo medio de espera;
- tiempo medio de retorno;
- tiempo medio de respuesta;
- número de cambios de contexto;
- proporción de asignación de CPU;
- equidad.

Ejemplos de sincronización:

- contención;
- tiempo bloqueado;
- rendimiento;
- comportamiento de lectores y escritores.

Ejemplos de memoria:

- conteos de fallos de página;
- comparaciones de políticas de reemplazo;
- uso de páginas físicas.

Los experimentos deben usar cargas de trabajo reproducibles.

Guarda la documentación de los experimentos en:

```text
docs/experiments/
```

Guarda la estructura de código y datos de las pruebas de rendimiento en:

```text
benchmarks/
```

---

# 17. Espacio de usuario

Prepara:

```text
user/
├── shell/
└── programs/
    └── demos/
```

Los programas de demostración deberían producir en el futuro escenarios educativos controlados como:

- proceso limitado por CPU;
- proceso limitado por E/S;
- contención de sincronización;
- interbloqueo;
- presión de memoria;
- comparación de planificadores;
- seguimiento de llamadas al sistema.

La shell pertenece al espacio de usuario cuando se llegue a esa etapa del proyecto.

---

# 18. Principios de diseño

Aplica los siguientes principios.

## 18.1 Separación de responsabilidades

Cada subsistema debe tener una responsabilidad claramente documentada.

No coloques comportamiento ajeno en módulos existentes solo por conveniencia.

---

## 18.2 Alta cohesión

El comportamiento relacionado pertenece al mismo módulo.

Un módulo debería representar un concepto coherente.

---

## 18.3 Bajo acoplamiento

Los módulos deberían depender de interfaces públicas explícitas, no de estructuras internas.

---

## 18.4 Ocultamiento de información

Las estructuras internas deberían permanecer privadas, salvo que otro módulo realmente las necesite.

No expongas detalles de implementación únicamente porque sea más fácil.

---

## 18.5 Política frente a mecanismo

Mantén los mecanismos genéricos separados de las políticas intercambiables.

Ejemplos:

- mecanismo del planificador frente a algoritmo del planificador;
- mecanismos de memoria virtual frente a política de reemplazo de páginas;
- infraestructura del monitor frente a métricas de cada subsistema.

---

## 18.6 Dirección de dependencias

No permitas dependencias bidireccionales arbitrarias.

Evita dependencias circulares.

Documenta las dependencias de alto nivel permitidas en:

```text
docs/architecture/dependencies.md
```

Una posible dirección inicial es:

```text
arch/x86_64
    |
core / drivers
    |
memory / process / sync
    |
scheduler / ipc / fs / syscall
    |
monitor / shell
```

Esta es una orientación, no una excusa para crear capas artificiales.

Reglas explícitas:

- el planificador no debe depender del monitor;
- memoria no debe depender del monitor;
- procesos no debe depender de la shell;
- el sistema de archivos no debe depender de la shell;
- el monitor puede depender de las APIs públicas de solo lectura de los subsistemas;
- el código de espacio de usuario no debe incluir encabezados privados del kernel.

---

# 19. Interfaces públicas y privadas

Cada módulo principal debería distinguir la API pública de la implementación interna.

Estructura preferida:

```text
kernel/<module>/
├── include/
│   └── minios/<module>/
│       └── public_api.hpp
└── src/
    ├── implementation.cpp
    └── internal.hpp
```

Los encabezados públicos contienen únicamente lo que necesitan otros módulos.

Los módulos ajenos no deben incluir encabezados internos sin una justificación cuidadosa.

Evita encabezados compartidos gigantes como:

```text
kernel.hpp
common.hpp
utils.hpp
```

salvo que su alcance sea muy acotado y esté justificado.

---

# 20. Filosofía de C++

Usa C++ simple, explícito y legible.

El lector objetivo es un estudiante de pregrado que conoce C/C++, pero que quizá todavía no sea experto en sistemas operativos.

Prefiere:

- tipos explícitos;
- flujo de control directo;
- funciones pequeñas;
- `enum class`;
- `constexpr` cuando corresponda;
- RAII cuando tenga sentido dentro de las restricciones del kernel;
- interfaces simples;
- propiedad clara.

Evita:

- metaprogramación ingeniosa con plantillas;
- herencia innecesaria;
- jerarquías gigantes de clases;
- despacho virtual excesivo;
- macros para el flujo de control normal;
- conversiones implícitas ocultas;
- marcos genéricos complejos;
- árboles profundos de herencia;
- abstracciones agregadas solo porque existe un patrón de diseño.

Un proyecto educativo de kernel no es un museo de patrones de diseño.

---

# 21. Patrones de diseño aceptables

Usa patrones únicamente cuando resuelvan un problema concreto.

Patrones potencialmente apropiados:

## Estrategia (Strategy)

Para políticas intercambiables como:

- política del planificador;
- política de reemplazo de páginas.

## Adaptador (Adapter)

Para:

- datos de Limine -> `BootInfo`;
- datos del cargador de arranque propio -> `BootInfo`.

## Fachada / límite de la API pública

Para exponer interfaces pequeñas de subsistemas.

## Instantánea de observabilidad / interfaz de métricas

Para el monitor educativo.

## Límite de abstracción del hardware

Para aislar detalles específicos de x86-64.

## Abstracción VFS

Para la independencia del sistema de archivos.

No inventes abstracciones como:

```text
SchedulerFactoryProviderManagerStrategy
```

salvo que un requisito real las exija.

---

# 22. Convenciones de nombres

Usa inglés de manera consistente en:

- identificadores del código fuente;
- APIs;
- nombres de directorios y archivos.

Los comentarios, docstrings y documentación de APIs deben escribirse en español, con UTF-8 y acentos cuando corresponda.

Toda la documentación existente y futura, incluidos los README y los documentos de arquitectura, debe estar en español. Los mensajes de commit también deben estar en español, con la convención de área/acción de CONTRIBUTING.md.

Convenciones recomendadas:

Directorios:

```text
snake_case
```

Archivos:

```text
snake_case.cpp
snake_case.hpp
```

Tipos/clases/estructuras:

```text
PascalCase
```

Funciones:

```text
snake_case
```

Variables:

```text
snake_case
```

Miembros privados:

```text
member_name_
```

Espacios de nombres:

```cpp
namespace minios {}
namespace minios::scheduler {}
namespace minios::memory {}
```

No anides excesivamente los espacios de nombres.

Elige una convención de nombres para las constantes y documéntala.

Sugerencia:

```text
kPascalCase
```

---

# 23. Formato

Crea:

```text
.clang-format
```

Usa un estilo conservador y legible.

Base sugerida:

- sangría de 4 espacios;
- sin tabulaciones;
- llaves consistentes;
- longitud de línea aproximada de 100 caracteres;
- formato consistente de punteros y referencias.

Se puede usar el estilo LLVM o Google como base, pero la legibilidad tiene prioridad.

Crea una configuración conservadora de:

```text
.clang-tidy
```

No actives cientos de comprobaciones ruidosas.

---

# 24. Advertencias del compilador

Cuando se introduzca la configuración del compilador, prefiere:

```text
-Wall
-Wextra
-Wpedantic
```

Considera `-Werror` únicamente cuando el proyecto sea lo bastante estable para que no dificulte el desarrollo inicial.

No desactives advertencias globalmente sin una justificación documentada.

---

# 25. Tamaño de funciones y archivos

Prefiere archivos y funciones con responsabilidades acotadas.

No impongas límites rígidos arbitrarios, pero evita:

- funciones de varios cientos de líneas;
- archivos que mezclan conceptos sin relación;
- un único archivo fuente gigante del kernel.

Divide por responsabilidad, no por cantidades arbitrarias de líneas.

---

# 26. Comentarios

Los comentarios deberían explicar:

- invariantes;
- supuestos de concurrencia;
- restricciones de hardware;
- comportamiento no evidente;
- ventajas y desventajas del diseño;
- precondiciones y poscondiciones;
- detalles específicos de la arquitectura.

No comentes sintaxis obvia.

Mal:

```cpp
// Incrementa el índice
index++;
```

Bien:

```cpp
// La tabla de páginas debe ser accesible mediante el mapeo actual
// antes de reemplazar CR3.
write_cr3(new_root);
```

---

# 27. Documentación de la API pública

Usa comentarios concisos de estilo Doxygen cuando sean útiles.

Ejemplo:

```cpp
/**
 * Selecciona el siguiente proceso ejecutable según la política activa.
 *
 * Precondiciones:
 * - El planificador está inicializado.
 * - El llamador mantiene el bloqueo del planificador.
 */
Process* select_next();
```

No conviertas cada función auxiliar privada en un ensayo.

---

# 28. Documentación de módulos

Cada módulo principal debe contener un `README.md`.

Cada README de módulo debe explicar:

```text
Propósito
Responsabilidades
Fuera de sus responsabilidades
API pública
Dependencias
Estado propio
Invariantes
Modelo de concurrencia
Métricas expuestas
Comportamiento ante fallos
Cómo extender el módulo
Trabajo futuro
```

Crea una plantilla reutilizable:

```text
docs/architecture/module_template.md
```

Un desarrollador nuevo debería poder comprender un módulo sin consultar a un agente de IA.

---

# 29. Registros de decisiones de arquitectura

Crea:

```text
docs/decisions/
```

Usa ADRs ligeros.

Nombres:

```text
ADR-001-kernel-architecture.md
ADR-002-boot-protocol.md
ADR-003-scheduler-policy-interface.md
```

Plantilla:

```markdown
# Título

## Estado
Propuesto / Aceptado / Reemplazado

## Contexto

## Decisión

## Alternativas consideradas

## Consecuencias
```

Crea:

```text
docs/decisions/ADR-template.md
docs/decisions/README.md
```

No generes decenas de ADRs especulativos.

Documenta únicamente decisiones ya tomadas o que se estén evaluando.

---

# 30. ADRs iniciales obligatorios

Crea ADRs iniciales para:

## ADR-001: Arquitectura del kernel

Decisión:

- kernel monolítico modular;
- inspirado en la filosofía educativa de xv6;
- arquitectura objetivo x86-64;
- implementación propia.

## ADR-002: Contrato de arranque

Decisión:

- kernel independiente del cargador de arranque;
- `BootInfo` compartido;
- Limine permitido para desarrollo o respaldo;
- el cargador de arranque UEFI propio puede integrarse más adelante.

## ADR-003: Separación de política y mecanismo

Decisión:

- mecanismo de planificación separado de la política;
- el mismo principio puede aplicarse al reemplazo de páginas y experimentos similares.

Mantenlos concisos.

---

# 31. Documentación del equipo

Crea:

```text
docs/TEAM.md
```

Incluye una tabla como:

```markdown
| Área | Responsable principal | Revisor | Estado |
|---|---|---|---|
| Cargador de arranque | Por definir | Por definir | Planificado |
| Núcleo del kernel | Por definir | Por definir | Planificado |
| Memoria | Por definir | Por definir | Planificado |
| Procesos | Por definir | Por definir | Planificado |
| Planificador | Por definir | Por definir | Planificado |
| Monitor | Por definir | Por definir | Planificado |
```

La responsabilidad sobre un área no implica derechos exclusivos de edición.

Significa:

- responsabilidad principal de comprenderla;
- primera persona revisora de los cambios;
- contacto para la documentación.

---

# 32. Documentación de traspaso entre agentes

Varios agentes de programación modificarán este proyecto.

Crea:

```text
docs/AGENT_HANDOFF.md
```

Su propósito es permitir que un segundo desarrollador con otro agente continúe de manera segura.

Debe explicar:

- arquitectura actual;
- convenciones del repositorio;
- fase actual;
- componentes completados;
- componentes incompletos;
- problemas conocidos actuales;
- invariantes importantes;
- APIs públicas actuales;
- decisiones arquitectónicas pendientes;
- cómo compilar y ejecutar;
- dónde encontrar las pruebas;
- en qué módulos se puede trabajar de manera independiente y segura.

Crea también:

```text
docs/CURRENT_STATE.md
```

Este documento debería actualizarse después de hitos importantes.

Secciones sugeridas:

```markdown
# Estado actual

## Fase actual

## Qué compila

## Qué se ejecuta

## Subsistemas implementados

## Subsistemas con declaraciones o implementaciones provisionales

## Problemas conocidos

## Ramas activas / áreas de trabajo

## Siguientes tareas recomendadas

## Interfaces que deben conservarse compatibles

## Cambios arquitectónicos recientes
```

Los agentes que modifiquen el proyecto deberían actualizar `CURRENT_STATE.md` cuando su trabajo cambie sustancialmente el estado del proyecto.

---

# 33. Reglas para agentes

Crea:

```text
AGENTS.md
```

en la raíz del repositorio.

Este archivo está destinado específicamente a los agentes de programación.

Debe incluir reglas como:

1. Lee `README.md`, `CONTRIBUTING.md`, el README del módulo correspondiente, los ADRs y `docs/CURRENT_STATE.md` antes de cambios importantes.
2. No cambies las interfaces públicas sin cuidado.
3. No cruces los límites de los módulos por conveniencia.
4. No muevas código específico de la arquitectura fuera de `kernel/arch/x86_64/`.
5. No introduzcas marcos grandes sin aprobación.
6. No cambies silenciosamente los supuestos de compilación.
7. No implementes características especulativas.
8. Actualiza la documentación cuando cambie la arquitectura.
9. Agrega pruebas o demostraciones reproducibles para cambios de comportamiento cuando sea práctico.
10. Deja TODOs con una justificación, no marcadores vagos.
11. Conserva la legibilidad para las personas.
12. Explica el código generado importante en comentarios o documentación.
13. No copies código de xv6.
14. Antes de modificar interfaces compartidas, identifica los módulos afectados.
15. Después de trabajo significativo, actualiza `docs/CURRENT_STATE.md`.

Incluye también:

```text
Si hay incertidumbre sobre la arquitectura, detente y documenta la pregunta
en lugar de inventar una decisión de diseño permanente.
```

---

# 34. Flujo de contribución

Crea:

```text
CONTRIBUTING.md
```

Usa un flujo ligero y accesible para estudiantes.

Recomendaciones:

- una rama por característica o corrección;
- commits pequeños y enfocados;
- revisión entre compañeros para cambios importantes;
- sin binarios generados en Git;
- sin refactorizaciones ajenas en commits de características;
- actualizar la documentación cuando cambien interfaces públicas;
- agregar pruebas o demostraciones cuando cambie el comportamiento.

Ejemplos de nombres de ramas:

```text
feature/scheduler-lottery
feature/physical-memory-manager
feature/kernel-monitor
fix/context-switch-stack
docs/boot-protocol
```

Los mensajes de commit deben estar en español, con un área de módulo/directorio y una acción breve en imperativo. Consulta CONTRIBUTING.md para la convención completa. Ejemplos:

```text
scheduler: agrega la interfaz de políticas
memory: agrega la base del asignador físico
monitor: expone las métricas del planificador
docs: documenta el contrato BootInfo
```

Evita procesos burocráticos sin un propósito concreto.

---

# 35. Lista de comprobación para revisión de código

Crea:

```text
docs/CODE_REVIEW_CHECKLIST.md
```

Incluye:

- ¿El cambio respeta los límites de los módulos?
- ¿El código específico de la arquitectura permanece dentro de `arch/x86_64`?
- ¿Las dependencias son necesarias?
- ¿Hay dependencias circulares?
- ¿Está justificado el nuevo estado global mutable?
- ¿Están documentados los supuestos de concurrencia?
- ¿La API pública es mínima?
- ¿Se actualizó la documentación?
- ¿Los nombres son comprensibles?
- ¿Otro estudiante puede explicar el código?
- ¿Se manejan las rutas de fallo?
- ¿Se introduce lógica duplicada?
- ¿Las métricas se exponen de manera clara?
- ¿Se incluyen pruebas o demostraciones cuando corresponde?
- ¿El cambio conserva la separación entre el cargador de arranque y el kernel?
- ¿El monitor usa APIs públicas de observación en lugar de estructuras internas?

---

# 36. Manejo de errores

Crea una filosofía simple de manejo de errores para todo el kernel.

Distingue:

- errores recuperables;
- solicitudes inválidas del usuario;
- fallos de inicialización;
- invariantes del kernel incumplidas;
- estados irrecuperables de hardware o del kernel.

Reserva el panic del kernel para fallos irrecuperables o violaciones de invariantes.

Crea soporte centralizado para panic y assert en:

```text
kernel/core/
```

No distribuyas bucles infinitos de detención improvisados por módulos sin relación.

---

# 37. Registro de mensajes y depuración

Crea:

```text
kernel/debug/
```

Prepara una abstracción pequeña para registrar mensajes.

Posibles niveles conceptuales:

```text
TRACE
DEBUG
INFO
WARN
ERROR
FATAL
```

La API de registro de mensajes no debe quedar vinculada permanentemente a un único dispositivo de salida.

Los destinos futuros de salida pueden incluir:

- terminal/framebuffer;
- puerto serie;
- funciones de depuración de QEMU.

No implementes un marco grande de registro de mensajes ahora.

---

# 38. Facilidad para realizar pruebas

Separa el acceso al hardware de la lógica pura cuando sea práctico.

Ejemplos:

- la selección de la política del planificador debería poder probarse por separado del hardware del temporizador;
- la lógica de selección de boletos de lotería debería poder probarse de manera independiente;
- la detección de ciclos del grafo de recursos debería poder probarse de manera independiente;
- la lógica de la política de reemplazo de páginas debería poder probarse por separado de la construcción de las tablas de páginas.

No crees abstracciones irreales únicamente para satisfacer las pruebas.

---

# 39. Configuración

Evita constantes mágicas dispersas por el repositorio.

Prepara un área pequeña y centralizada de configuración en tiempo de compilación para valores como:

- política predeterminada del planificador;
- quantum del planificador;
- número máximo de procesos;
- tamaño de la pila del kernel;
- nivel de registro de mensajes.

No crees un marco complejo de configuración.

---

# 40. Uso correcto de encabezados

Los encabezados deben incluir lo que requieren directamente.

Prefiere declaraciones adelantadas cuando corresponda.

Evita dependencias transitivas accidentales.

Un módulo no debe compilar únicamente porque un encabezado ajeno incluye por casualidad algo que necesita.

---

# 41. Estado global

Evita el estado global mutable sin control.

Si el estado global del kernel es necesario:

- centralízalo;
- documenta su propiedad;
- documenta las reglas de concurrencia;
- expónlo mediante interfaces acotadas.

No crees acceso global arbitrario a tablas de procesos, colas de ejecución o estructuras internas de memoria.

---

# 42. Documentación de concurrencia

Todo módulo afectado por ejecución concurrente debe documentar:

- a qué datos se puede acceder de manera concurrente;
- qué bloqueo protege cada estado;
- el orden de adquisición si existen varios bloqueos;
- si las interrupciones deben estar desactivadas;
- si quien llama debe mantener un bloqueo;
- si una función puede bloquearse.

Esto es especialmente importante para:

- planificador;
- gestor de procesos;
- primitivas de sincronización;
- asignador de memoria;
- VFS;
- IPC.

---

# 43. Invariantes

Las invariantes importantes deben documentarse cerca del módulo que las posee.

Ejemplos:

- todo proceso RUNNING debe estar asignado exactamente a una CPU;
- las páginas físicas libres nunca deben aparecer en el conjunto de páginas asignadas;
- un proceso en estado BLOCKED no debe existir en una cola de procesos listos;
- las operaciones del monitor no deben modificar directamente el estado privado de los subsistemas.

No dependas de que un agente recuerde estas reglas de conversaciones anteriores.

---

# 44. Definición de terminado

Agrega una definición ligera de terminado a `CONTRIBUTING.md`.

Una característica significativa no está completa simplemente porque compile.

Cuando corresponda, terminarla requiere:

- que exista una implementación;
- que la interfaz pública esté documentada;
- que el README del módulo esté actualizado;
- que el comportamiento ante fallos esté definido;
- que exista una prueba o demostración reproducible;
- que se expongan métricas al monitor cuando sean útiles;
- que no se introduzcan dependencias innecesarias;
- que otro integrante del equipo pueda explicarla;
- que `docs/CURRENT_STATE.md` esté actualizado cuando cambie el estado del proyecto.

---

# 45. Idioma de la documentación

Toda la documentación existente y futura del proyecto debe estar escrita en español, incluidos todos los archivos Markdown, README, documentos de arquitectura, contratos, ADRs, plantillas e instrucciones para agentes.

Los asuntos y cuerpos de los commits también deben estar en español, siguiendo CONTRIBUTING.md. Los identificadores del código, las APIs y los nombres de archivos y directorios deben permanecer en inglés. Los comentarios, docstrings y documentación de APIs deben estar en español.

La documentación en español permite que todo el equipo comprenda el proyecto. Los nombres técnicos del código en inglés mantienen la consistencia con:

- documentación de x86;
- documentación de UEFI;
- QEMU;
- xv6;
- documentación de compiladores;
- literatura de sistemas operativos.

---

# 46. Requisitos del README raíz

Crea un `README.md` útil en la raíz.

Debe explicar:

1. Qué es MiniOS.
2. Propósito académico.
3. Filosofía educativa.
4. Arquitectura de alto nivel.
5. Por qué el kernel es monolítico modular.
6. Relación con xv6.
7. Declaración explícita de que no se copia código de xv6.
8. Arquitectura objetivo.
9. Separación entre el cargador de arranque y el kernel.
10. `BootInfo`.
11. Estructura del repositorio.
12. Principales subsistemas del kernel.
13. Concepto de políticas intercambiables.
14. Concepto del monitor educativo.
15. Estado actual de implementación.
16. Instrucciones de compilación y ejecución cuando estén disponibles.
17. Cómo contribuir.
18. Dónde se encuentran los ADRs.
19. Dónde se documenta el estado actual del proyecto.
20. Cómo debería comenzar a trabajar otro agente en el proyecto.

Un estudiante nuevo debería comprender el repositorio sin necesitar contexto de conversaciones privadas.

---

# 47. Documentación obligatoria durante la inicialización

El agente de inicialización debe crear como mínimo:

```text
README.md
CONTRIBUTING.md
AGENTS.md

docs/
├── TEAM.md
├── CURRENT_STATE.md
├── AGENT_HANDOFF.md
├── CODE_REVIEW_CHECKLIST.md
│
├── architecture/
│   ├── overview.md
│   ├── dependencies.md
│   └── module_template.md
│
├── boot/
│   ├── boot_protocol.md
│   └── bootloader_kernel_contract.md
│
└── decisions/
    ├── README.md
    ├── ADR-template.md
    ├── ADR-001-kernel-architecture.md
    ├── ADR-002-boot-protocol.md
    └── ADR-003-policy-mechanism-separation.md
```

Cada módulo principal del kernel también debería contener un `README.md` pequeño y legible para las personas.

---

# 48. Scripts

Crea archivos provisionales para:

```text
scripts/run-qemu.sh
scripts/debug-qemu.sh
scripts/build-image.sh
```

Si todavía no existe suficiente implementación para hacerlos funcionales, deben indicar claramente los TODOs en lugar de inventar comandos falsos.

Nunca finjas que el proyecto compila cuando no lo hace.

---

# 49. Sistema de compilación

Prepara una base mínima para:

- compilación del kernel;
- compilación del cargador de arranque;
- futura compilación del espacio de usuario.

Se puede usar CMake junto con Make, pero no inventes una configuración elaborada de herramientas de compilación cruzada antes de conocer las decisiones necesarias.

Si asumes algo sobre las herramientas de compilación, documéntalo explícitamente.

El sistema de compilación debe mantener:

- cargador de arranque;
- kernel;
- programas de usuario

separados lógicamente.

---

# 50. Exclusiones de Git

Crea un `.gitignore` adecuado.

Excluye como mínimo:

- archivos objeto;
- binarios;
- directorios de compilación;
- imágenes de disco generadas;
- imágenes ISO;
- archivos temporales de QEMU;
- archivos temporales del IDE o editor;
- registros cuando corresponda.

No excluyas accidentalmente documentación fuente ni configuración.

---

# 51. No aparentar que está completo

Esta es una regla estricta.

No crees implementaciones ficticias grandes solo para que el repositorio parezca terminado.

Prefiere:

```cpp
// TODO: Implementar después de aprobar el contrato de políticas del planificador.
```

antes que cientos de líneas basadas en supuestos que el equipo no ha aprobado.

Una implementación provisional debe comunicar claramente:

- por qué existe;
- qué decisión está pendiente;
- qué responsabilidad futura corresponde a ese lugar.

---

# 52. La legibilidad humana es un requisito obligatorio

Cada archivo generado debe ser comprensible para un estudiante.

Prefiere código convencional, explícito y predecible antes que código ingenioso.

Cuando dos diseños sean funcionalmente equivalentes, prefiere el que sea más fácil de:

- leer;
- explicar;
- depurar;
- revisar;
- probar;
- modificar;
- defender oralmente.

Las personas evaluarán el proyecto.

La comodidad de la IA es secundaria.

---

# 53. Política de código generado por IA

Se permite y se espera que los agentes de programación ayuden en el desarrollo.

Sin embargo:

- los agentes deben seguir la arquitectura del repositorio;
- los estudiantes deben poder revisar el código generado;
- ningún agente debe introducir silenciosamente una nueva arquitectura;
- ningún agente debe tomar decisiones importantes de diseño sin documentarlas;
- ningún agente debe crear acoplamiento oculto;
- ningún agente debe sobrescribir otro módulo sin cuidado;
- los cambios generados deberían ser lo bastante pequeños para revisarlos;
- el equipo debe poder explicar cada subsistema importante.

Cuando un agente tome una decisión de diseño significativa, debe:

- usar un ADR existente;
- actualizar un ADR;
- o proponer un ADR nuevo en lugar de ocultar la decisión en el código.

---

# 54. Reglas de desarrollo paralelo

El repositorio debe admitir que varios desarrolladores trabajen simultáneamente.

Para reducir conflictos de integración:

- mantén límites claros entre módulos;
- evita archivos centrales gigantes;
- evita un único encabezado global modificado por cada característica;
- usa READMEs locales de cada módulo;
- mantén las implementaciones de políticas en archivos fuente separados;
- usa pruebas independientes;
- documenta los contratos públicos;
- evita mezclar refactorizaciones con cambios de características.

Una persona que trabaje en planificación por lotería no debería necesitar modificar las estructuras internas de memoria.

Una persona que trabaje en el cargador de arranque no debería necesitar modificar las estructuras internas del planificador.

Una persona que trabaje en el monitor no debería consultar datos privados del planificador.

---

# 55. Fases sugeridas de desarrollo inicial

Documenta la siguiente secuencia aproximada de desarrollo en los documentos de planificación del proyecto.

```text
Fase 0
Repositorio + arquitectura + documentación

Fase 1
Arranque hasta la entrada al kernel

Fase 2
Terminal + inicialización de arquitectura + interrupciones + temporizador

Fase 3
Bases de memoria física y virtual

Fase 4
Procesos + PCB + cambio de contexto

Fase 5
Base del planificador

Fase 6
Monitor educativo + preparación de la shell

Fase 7
Sincronización + llamadas al sistema + shell de usuario + sistema de archivos básico

Fase 8
Políticas alternativas

Fase 9
Pruebas de rendimiento y experimentos

Fase 10
Integración del cargador de arranque propio y estabilización final
```

Esta es una orientación, no un plan rígido de desarrollo en cascada.

---

# 56. Experimentos educativos iniciales

La arquitectura debería permitir estos experimentos futuros.

## Planificador

Políticas:

- FCFS;
- Round Robin;
- lotería.

Posibles mediciones:

- tiempo de espera;
- tiempo de retorno;
- tiempo de respuesta;
- cambios de contexto;
- asignación de CPU;
- equidad.

## Sincronización

Mecanismos:

- mutex;
- semáforo;
- bloqueo de lectores y escritores.

Posibles mediciones:

- tareas bloqueadas;
- contención;
- rendimiento;
- comportamiento de lectores y escritores.

## Memoria

Posibles políticas:

- FIFO;
- CLOCK / segunda oportunidad.

Posibles mediciones:

- fallos de página;
- conteos de reemplazos;
- uso de memoria.

## Interbloqueos

Posibles experimentos:

- generar intencionalmente un interbloqueo;
- mostrar relaciones de espera;
- detectar ciclos;
- demostrar una regla de prevención.

Estas son capacidades futuras, no requisitos de inicialización.

---

# 57. Qué debe hacer ahora el agente de inicialización

El agente que recibe este archivo debe realizar las siguientes tareas en orden.

## Paso 1: Inspeccionar el repositorio existente

Antes de crear archivos:

- inspecciona el contenido actual;
- conserva el trabajo existente que sea útil;
- no sobrescribas archivos a ciegas.

Si el repositorio está vacío, continúa normalmente.

---

## Paso 2: Evaluar esta arquitectura

Informa brevemente:

- cualquier inconsistencia importante;
- cualquier dependencia peligrosa;
- cualquier directorio fundamental faltante;
- cualquier cambio que recomiendes.

No rediseñes el proyecto sin aprobación.

Las mejoras estructurales pequeñas son aceptables si están justificadas.

---

## Paso 3: Crear la estructura base del repositorio

Crea la estructura de directorios acordada.

No implementes subsistemas completos.

---

## Paso 4: Crear documentación para las personas

Crea toda la documentación obligatoria del proyecto.

Esto es obligatorio.

Otro estudiante con otro agente de programación debe poder clonar el repositorio, leer la documentación y comprender:

- qué es el proyecto;
- cómo está organizado;
- qué está implementado actualmente;
- qué puede modificar de manera segura;
- qué contratos deben permanecer estables;
- cuáles son las siguientes tareas.

---

## Paso 5: Crear documentación para agentes

Crea:

```text
AGENTS.md
docs/AGENT_HANDOFF.md
docs/CURRENT_STATE.md
```

Estos documentos deben contener suficiente contexto para que una nueva sesión de agente continúe sin depender del historial de conversaciones anteriores.

---

## Paso 6: Crear únicamente interfaces mínimas

Crea únicamente interfaces fundamentales pequeñas cuando aclaren los límites de los módulos.

Ejemplos:

- `BootInfo`;
- interfaz de política del planificador;
- tipos de instantáneas de métricas;
- estructura mínima de la API de panic y registro de mensajes.

No crees implementaciones completas.

---

## Paso 7: Crear la configuración de formato y análisis estático

Crea:

```text
.clang-format
.clang-tidy
```

Mantén la configuración conservadora y legible.

---

## Paso 8: Crear las reglas de contribución

Crea:

```text
CONTRIBUTING.md
docs/CODE_REVIEW_CHECKLIST.md
docs/TEAM.md
```

---

## Paso 9: Crear la infraestructura de ADRs

Crea las plantillas de ADRs y las decisiones iniciales de arquitectura aceptadas o propuestas.

---

## Paso 10: Crear archivos provisionales de compilación

Crea una estructura mínima de compilación.

No afirmes que la compilación fue exitosa salvo que realmente funcione.

---

## Paso 11: Mostrar el resultado final

Al terminar, muestra:

1. un resumen breve de lo creado;
2. el árbol completo del repositorio;
3. los contratos arquitectónicos más importantes;
4. cualquier decisión pendiente;
5. la siguiente tarea de implementación recomendada;
6. los archivos que otro desarrollador o agente debería leer primero.

---

# 58. Archivos que un desarrollador nuevo debe leer primero

Documenta este orden de incorporación:

```text
1. README.md
2. docs/CURRENT_STATE.md
3. docs/architecture/overview.md
4. docs/architecture/dependencies.md
5. docs/decisions/
6. CONTRIBUTING.md
7. AGENTS.md
8. README.md del módulo correspondiente
```

Para trabajar en el cargador de arranque, lee además:

```text
docs/boot/boot_protocol.md
docs/boot/bootloader_kernel_contract.md
```

Para trabajar en el planificador, lee además:

```text
kernel/scheduler/README.md
ADR-003-policy-mechanism-separation.md
```

---

# 59. Regla final

No optimices este repositorio para el agente que lo está editando actualmente.

Optimízalo para el estudiante que lo abra dentro de dos semanas, haya olvidado la mitad de los detalles de implementación y todavía necesite comprender qué está haciendo el sistema.

El propio repositorio debe contener el conocimiento del proyecto.
