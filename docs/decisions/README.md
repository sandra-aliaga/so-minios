# Registros de decisiones de arquitectura

Los ADRs registran decisiones relevantes para que estudiantes y agentes no dependan del historial del chat. Mantener cada decisión concisa y actualizar referencias al sustituirla. Una decisión aceptada no implica que su implementación exista.

| Registro | Estado | Decisión |
|---|---|---|
| [ADR-001](ADR-001-kernel-architecture.md) | Aceptado | Kernel independiente x86-64 monolítico modular |
| [ADR-002](ADR-002-boot-protocol.md) | Aceptado | Frontera compartida BootInfo independiente del loader |
| [ADR-003](ADR-003-policy-mechanism-separation.md) | Aceptado | Separar mecanismo y política intercambiable |
| [ADR-004](ADR-004-academic-boot-profile.md) | Aceptado | Perfil académico UEFI, ELF64 estático, HHDM y una CPU |
| [ADR-005](ADR-005-a1-build-and-diagnostics.md) | Aceptado | Compilación freestanding y diagnóstico A1 probado en QEMU |
| [ADR-007](ADR-007-physical-pages-and-owned-paging.md) | Aceptado e integrado | Bitmap físico, tablas/pila propias y recuperación segura |
| [ADR-006](ADR-006-a2-interrupts-and-timer.md) | Aceptado | GDT/TSS/IST propias, IRQ PIC y temporizador PIT |
| [ADR-008](ADR-008-runtime-interfaces.md) | Aceptado e integrado | Contextos cooperativos, frame IRQ, estados y propiedad de pilas |
| [ADR-009](ADR-009-preemptive-runtime.md) | Aceptado e integrado | Coordinador, recursos de tareas y preempción al retorno de IRQ |
| [ADR-010](ADR-010-user-entry-and-call-abi.md) | ABI aprobada; implementación en revisión | Entrada CPL 3, int 0x80 y fallos de usuario |
| [ADR-012](ADR-012-process-thread-ownership.md) | Aceptado; implementación en revisión | PCB dueño de recursos y ThreadId con contexto/pilas propios |
| [ADR-013](ADR-013-minimal-user-services.md) | Integrado en PR #36 | Servicios mínimos, copias validadas y consola no bloqueante |
| [ADR-014](ADR-014-embedded-user-shell.md) | Validado en PR #37 | Shell C++ CPL 3 embebida sobre B5/B6 |
| [ADR-015](ADR-015-custom-loader-toolchain.md) | Propuesto | Toolchain clang/lld del loader UEFI propio |
| [ADR-016](ADR-016-vfs-ramfs-profile.md) | Perfil aprobado; implementación en revisión | Primer contrato VFS/RAMFS y ampliación de servicios A6 |
| [ADR-017](ADR-017-blocking-mutex.md) | Integrado en PR #38 | Mutex FIFO con suspensión real y propiedad |

Usar [ADR-template.md](ADR-template.md) para nuevas decisiones relevantes. Marcar propuestas pendientes como `Propuesto`, no `Aceptado`. El toolchain de producción, modelo SMP y servicios completos de llamadas al sistema siguen pendientes; consulta la [planificación](../planning.md). Los ADRs, las plantillas y toda la documentación se escriben en español.
