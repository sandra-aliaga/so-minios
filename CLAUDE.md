# MiniOS: contexto breve para Claude Code

Las reglas del proyecto están en `AGENTS.md`. Léelas si todavía no están en tu contexto; no dupliques sus instrucciones en otros archivos.

Repositorio: `sandra-aliaga/so-minios`. Project: `sandra-aliaga`, número `4`. Persona A: `sandra-aliaga`; persona B: `KarlaBedregal`. Las etiquetas `persona:A` y `persona:B` identifican el trabajo de cada una; las tareas conjuntas tienen ambas.

Para trabajar, leer el issue elegido con `gh issue view` y seguir `docs/TASK_WORKFLOW.md`. Leer `docs/CURRENT_STATE.md`, el README del módulo y únicamente los contratos/ADRs necesarios para ese paquete. No consumir toda la guía histórica en cada sesión.

- Comprobar dependencias antes de integrar; una prueba de lógica puede empezar antes cuando el issue lo indique.
- Cambiar el estado a `In progress` al comenzar, dejar evidencia real y pasar a `In review` cuando esté listo para revisar.
- Registrar bloqueos, cambios de API y siguiente paso en el issue.
- Marcar `Done` y cerrar solo cuando se hayan cumplido criterios, revisión e integración.
- Respetar archivos de la otra persona y coordinar interfaces públicas.
- No crear más tareas ni modificar tarjetas ajenas al paquete solicitado sin instrucción del usuario.

Este archivo facilita el contexto inicial; no implementa una integración ni concede acceso a GitHub. El agente necesita terminal y una sesión propia de `gh` con los permisos del equipo.
