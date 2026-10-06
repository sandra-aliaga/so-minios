# Lista de revisión de código

Usar los puntos aplicables sin convertir cambios pequeños en un trámite innecesario.

- [ ] Se respetan responsabilidades y fronteras públicas y privadas.
- [ ] El código específico de arquitectura permanece en `kernel/arch/x86_64/`.
- [ ] Las dependencias son necesarias y sin ciclos; no se incluyen headers privados de otros módulos.
- [ ] El estado global mutable tiene propiedad y reglas de acceso justificadas.
- [ ] Se documentan acceso concurrente, estado protegido, orden de bloqueos, interrupciones y esperas.
- [ ] Las APIs son mínimas, incluyen requisitos directos y definen propiedad y vida útil.
- [ ] Los nombres y el control son claros; otro estudiante puede explicar el código.
- [ ] Los errores están definidos; el pánico se reserva para invariantes rotas o estados irrecuperables.
- [ ] No se introducen duplicación, frameworks ni funciones especulativas innecesarias.
- [ ] Las métricas usan APIs públicas; el control está separado y el estado privado permanece privado.
- [ ] El monitor no inspecciona ni modifica estructuras privadas.
- [ ] Se conserva la independencia loader/kernel y el contrato compartido de arranque.
- [ ] Se actualizan documentación, ADRs y estado actual afectados.
- [ ] Los cambios de comportamiento tienen pruebas o demos reproducibles apropiadas.
- [ ] Pasan formato, comprobaciones y hooks aplicables; se comunican las limitaciones reales.
- [ ] No se incluyen binarios generados ni código copiado de xv6.
