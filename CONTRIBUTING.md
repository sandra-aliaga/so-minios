# Cómo contribuir

Leer los documentos iniciales indicados en [README.md](README.md) antes de modificar un módulo. Usar una rama por función o corrección, commits enfocados y revisión de compañeros para arquitectura, contratos compartidos, concurrencia o comportamiento importante. La [tabla del equipo](docs/TEAM.md) identifica responsables de revisión, no derechos exclusivos de edición.

Ejemplos de ramas: `feature/scheduler-lottery`, `feature/physical-memory-manager`, `fix/context-switch-stack`, `docs/boot-protocol`. Los asuntos de commit siguen la convención siguiente.

No incluir binarios, imágenes, logs ni resultados de compilación en Git. Evitar refactorizaciones ajenas al objetivo. Describir cambios de interfaces públicas, identificar sus consumidores y actualizar documentación y comprobaciones juntos. Está prohibido copiar código de xv6.

## Mensajes de commit

Escribir el asunto y el cuerpo opcional en español. Usar este formato:

```text
área: acción breve en español
```

El área es el módulo o directorio afectado: `boot`, `core`, `scheduler`, `memory`, `process`, `sync`, `syscall`, `monitor`, etc. Usar `docs` para documentación, `build` para compilación y herramientas, `tests` para pruebas y `repo` para preparación del repositorio. Conservar los identificadores técnicos.

Comenzar la acción con un verbo imperativo concreto, como `agrega`, `corrige`, `documenta`, `simplifica` o `elimina`. Procurar no superar 72 caracteres en el asunto y no terminarlo con punto. Cada commit describe un cambio coherente. Evitar asuntos vagos como `cambios`, `arreglos` o `avance`.

```text
repo: prepara la estructura inicial de MiniOS
scheduler: agrega la interfaz de políticas
memory: corrige la reserva de páginas del kernel
docs: documenta el contrato BootInfo
build: configura las comprobaciones de formato
```

Si el cambio necesita contexto, separar el cuerpo del asunto con una línea en blanco y explicar motivo y validación. Mencionar limitaciones y referenciar issues o ADRs existentes cuando corresponda. Los cambios pequeños y evidentes solo necesitan asunto. Describir comportamiento verificado, sin afirmar un kernel funcional ni pruebas que no se ejecutaron.

```text
memory: corrige la reserva de páginas del kernel

Evita que el asignador reutilice memoria ocupada por la imagen del kernel.
Validación: prueba de regiones reservadas y arranque en QEMU.
Refs: #12
```

El ejemplo muestra el formato, no acredita una implementación ni un issue existente. Los cambios de ABI pública deben identificar consumidores afectados en el cuerpo y enlazar el contrato o ADR actualizado.

## Convenciones de código e idioma

Toda la documentación Markdown actual y futura, y los mensajes de commit, se escriben en español. Los identificadores, APIs y rutas permanecen en inglés. Los comentarios, docstrings y documentación de APIs se escriben en español. Archivos, directorios, funciones y variables usan `snake_case`; tipos usan `PascalCase`; constantes usan `kPascalCase`; miembros privados terminan en `_`. Usar `minios` con espacios de nombres poco anidados.

Escribir C++ explícito y legible, con funciones pequeñas, propiedad clara, `enum class` y control directo. Evitar frameworks especulativos, trucos de plantillas, herencia innecesaria y variables globales mutables sin control. Cada header incluye sus dependencias directas. Las declaraciones públicas van en `include/minios/<module>/`; las implementaciones privadas, en `src/`.

Las comprobaciones locales usan C++17 como decisión provisional, no como toolchain definitivo del kernel. Los scripts Python siguen `.ruff.toml` mediante `ruff format` y `ruff check`; Make invoca ambos con la configuración explícita. `.clang-format` es la referencia de C/C++: cuatro espacios, sin tabuladores y anchura objetivo de 100 columnas. Los comentarios y docstrings se escriben en español natural con UTF-8, explican decisiones no evidentes y son concisos. Mantener en inglés los identificadores técnicos citados.

## Preparar el entorno

Seguir [SETUP.md](docs/SETUP.md) en cada máquina y activar los hooks en cada clon antes de contribuir. Registrar herramientas adicionales cuando la implementación las necesite.

## Flujo de validación

Revisar formatter, linter, estándar del lenguaje y hooks antes de editar. Después de modificar código:

```sh
make format
make format-check
make check
make lint
```

Formatear cada archivo fuente modificado y revisar el código y diff completos tras el formato. Ejecutar compilación, comprobaciones y pruebas de comportamiento relevantes. Compilar headers y comprobar el ABI no demuestra corrección durante la ejecución. Añadir pruebas o demos relevantes cuando sea práctico; los cambios de documentación de bajo impacto y las declaraciones no necesitan pruebas de ejecución redundantes.

`.pre-commit-config.yaml` reutiliza las comprobaciones de formato y contratos. En un repositorio válido, instalar con `prek install` y ejecutar `prek run --all-files`. Git está inicializado y el usuario instaló `.git/hooks/pre-commit`, que es ejecutable. Esta sesión monta `.git` en solo lectura; reinstalar desde una terminal local con escritura. Mientras no haya archivos registrados en Git, `--all-files` puede omitir las comprobaciones; usar `prek run --files <paths>` para archivos explícitos. Reutilizar la configuración existente sin añadir herramientas redundantes.

## Criterios de finalización

Una función está completa cuando se cumplen los puntos aplicables:

- Existen implementación y comportamiento ante errores definidos.
- Las interfaces y documentos explican propiedad e invariantes.
- Pruebas o demos reproducibles verifican el comportamiento.
- Las métricas útiles del monitor se obtienen mediante APIs públicas.
- Las dependencias son mínimas y sin ciclos.
- Otro compañero puede explicar el código y sus supuestos de concurrencia.
- Las decisiones de arquitectura usan o actualizan un ADR.
- [CURRENT_STATE.md](docs/CURRENT_STATE.md) refleja cambios relevantes del proyecto.

Coordinar cambios de ABI compartida con ambas rutas de arranque y los consumidores del kernel antes de integrarlos. Para código concurrente, documentar estado protegido, orden de bloqueos, interrupciones, obligaciones del llamador y posibilidad de espera. Usar la [lista de revisión](docs/CODE_REVIEW_CHECKLIST.md).

## Integración continua

Consultar [docs/CI.md](docs/CI.md). Las PRs deben pasar formato, contratos, pruebas host, ELF, análisis y QEMU desde una compilación limpia. Al añadir una suite CMake, registrar también su ejecutable en `host_checks`; no depender de binarios de builds anteriores. CI fija clang-format 22.1.8 y Ruff 0.16.4. Los checks solo bloquean el merge cuando se configuran como obligatorios en GitHub.
