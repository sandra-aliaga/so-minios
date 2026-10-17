# Instrucciones para agentes

## Empezar por el contexto del repositorio

Antes de realizar cambios importantes, leer `README.md`, `CONTRIBUTING.md`, `docs/CURRENT_STATE.md`, los documentos de arquitectura y ADRs relevantes y el README del módulo afectado. Leer `docs/AGENT_HANDOFF.md` al continuar otra sesión. El estado vigente está en docs/CURRENT_STATE.md: A1/A2 y B1/J1 están integrados; C0/A3 y B2/B3 están integrados; J2 conecta tareas en variantes de cooperación y preempción según ADR-009. Los contratos con declaraciones no son implementaciones funcionales y las pruebas host no demuestran ejecución de tareas.

## Arquitectura y colaboración

- No cambiar interfaces públicas sin cuidado. Identificar los módulos afectados y actualizar consumidores, documentos y comprobaciones juntos.
- Respetar las fronteras de módulos; no incluir headers privados de otro módulo por conveniencia.
- Mantener las operaciones x86-64 de bajo nivel en `kernel/arch/x86_64/`.
- El estado de procesos pertenece a su gestor y la selección de políticas al planificador. No introducir dependencias circulares.
- El monitor observa instantáneas públicas y usa controles separados. El código de usuario no incluye headers privados del kernel.
- No introducir frameworks grandes sin aprobación, funciones especulativas ni cambios silenciosos de compilación o toolchain.
- Priorizar la legibilidad humana. El código generado importante debe poder explicarse mediante comentarios o documentos concisos.
- Nunca copiar código fuente de xv6.
- Dejar TODOs con motivo, decisión pendiente y responsabilidad futura.
- Actualizar arquitectura y ADRs cuando cambien; actualizar `docs/CURRENT_STATE.md` después de trabajo significativo.
- Añadir pruebas relevantes o demos reproducibles para cambios de comportamiento cuando sea práctico.
- Coordinar quién edita cada archivo antes del trabajo paralelo y mantener independientes los cambios de cada módulo.

Ante dudas de arquitectura, detener el trabajo que dependa de esa decisión y documentar la pregunta, en vez de inventar un diseño permanente. Registrar la duda en los documentos de traspaso o estado actual y continuar el trabajo independiente que sea seguro.

## Idioma de documentación y commits

Toda la documentación Markdown actual y futura debe escribirse en español, incluidos README, ADRs, guías de agentes, contratos y plantillas. Los mensajes de commit también se escriben en español. Los identificadores, APIs y rutas permanecen en inglés. Los comentarios, docstrings y documentación de APIs se escriben en español. Esta regla sustituye cualquier indicación anterior que limite el español a los README o exija documentación en inglés.

Seguir la convención `área: acción imperativa en español` de CONTRIBUTING.md. Usar nombres de módulos como áreas y explicar motivo y validación en español cuando el commit necesite cuerpo.

## Herramientas locales eficientes

Usar el MCP de Context7 solo cuando el usuario lo solicite explícitamente, normalmente para documentación.

Trabajar dentro del directorio real del proyecto. Localizar rutas con búsquedas acotadas de `rg` y leer implementaciones, consumidores y pruebas relevantes. Evitar volcados de todo el repositorio y directorios generados salvo necesidad.

RTK está instalado. Usarlo selectivamente para salidas extensas de pruebas, por ejemplo `rtk test make check`, preservando el comando del proyecto y su código de salida. Usar lecturas nativas y diffs completos de Git para implementar y revisar. Recuperar salidas filtradas poco claras con `rtk recall HASH --full`. Nunca envolver comandos con secretos ni salidas que deban analizarse automáticamente.

Para conocer el repositorio o preparar su flujo de trabajo, usar la habilidad `efficient-repo-workflow`. Playwright CLI y prek están instalados; preferir las versiones locales del proyecto. Serena es opcional mediante `codex-serena /path/to/project`; activar solo este proyecto, nunca el directorio personal.

`render-terminal-capture` está instalado para capturas de terminal y código. Leer su `--help` y usar salida real o fragmentos reales, nunca evidencia inventada.

## Formato y comprobaciones

Antes de editar código, revisar formatter, linter, estándar del lenguaje, nombres y hooks. Seguir CONTRIBUTING.md y la configuración versionada. Usar nombres técnicos convencionales, funciones enfocadas, control explícito y responsabilidades claras. No traducir identificadores para adaptarlos al idioma de la conversación.

Mantener comentarios concisos, útiles y en español; explicar decisiones no evidentes, usar UTF-8 con acentos cuando corresponda y evitar adornos. Conservar en inglés los identificadores técnicos citados.

Después de cambiar código, formatear todos los archivos fuente modificados, comprobar el formato, ejecutar las verificaciones relevantes y hooks existentes y revisar el código resultante y el diff completo. Reutilizar el flujo de hooks existente sin herramientas redundantes. Git está inicializado y el usuario instaló el hook pre-commit. Esta sesión monta `.git` en solo lectura; reinstalar hooks desde una terminal local con escritura mediante `make hooks` cuando sea necesario. Aquí pueden ejecutarse comprobaciones sobre archivos explícitos usando una caché PREK_HOME escribible.

## Prioridades actuales

Conservar la cuota del agente para los proyectos universitarios del usuario. Preferir herramientas ligeras, contexto acotado y comprobaciones enfocadas. Añadir frameworks, índices o agentes adicionales solo si el trabajo justifica su costo; evitar planificación y revisión redundantes.

Posponer herramientas adicionales. Cuando el usuario indique que volvió al desarrollo profesional, revisar `/home/leeeen/.local/share/codex-workflow/PENDIENTES.md` y recomendar solo lo adecuado. Es un recordatorio conversacional, no una instalación programada.
