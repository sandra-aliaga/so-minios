# Árbol del repositorio

Solo archivos de la base del proyecto; se excluyen compilaciones, cachés generadas y directorios protegidos del entorno.

```text
MiniOS/
├── benchmarks/
│   ├── memory/
│   │   └── .gitkeep
│   ├── scheduler/
│   │   └── .gitkeep
│   ├── synchronization/
│   │   └── .gitkeep
│   └── README.md
├── boot/
│   ├── custom/
│   │   ├── include/
│   │   │   └── .gitkeep
│   │   ├── src/
│   │   │   └── .gitkeep
│   │   └── README.md
│   └── limine/
│       └── README.md
├── docs/
│   ├── architecture/
│   │   ├── dependencies.md
│   │   ├── diagrams.md
│   │   ├── module_template.md
│   │   └── overview.md
│   ├── boot/
│   │   ├── boot_protocol.md
│   │   └── bootloader_kernel_contract.md
│   ├── decisions/
│   │   ├── ADR-001-kernel-architecture.md
│   │   ├── ADR-002-boot-protocol.md
│   │   ├── ADR-003-policy-mechanism-separation.md
│   │   ├── ADR-004-academic-boot-profile.md
│   │   ├── ADR-template.md
│   │   └── README.md
│   ├── experiments/
│   │   └── README.md
│   ├── kernel/
│   │   └── README.md
│   ├── AGENT_HANDOFF.md
│   ├── CODE_REVIEW_CHECKLIST.md
│   ├── COURSE_REQUIREMENTS.md
│   ├── CURRENT_STATE.md
│   ├── OS_WORK_PLAN.md
│   ├── REPOSITORY_TREE.md
│   ├── SETUP.md
│   ├── TASKS_INDEX.md
│   ├── TASK_WORKFLOW.md
│   ├── TEAM.md
│   └── planning.md
├── kernel/
│   ├── arch/
│   │   └── x86_64/
│   │       ├── include/
│   │       │   └── minios/
│   │       │       └── arch/
│   │       │           └── x86_64/
│   │       │               └── .gitkeep
│   │       ├── src/
│   │       │   ├── boot/
│   │       │   │   └── .gitkeep
│   │       │   ├── cpu/
│   │       │   │   └── .gitkeep
│   │       │   ├── gdt/
│   │       │   │   └── .gitkeep
│   │       │   ├── interrupts/
│   │       │   │   └── .gitkeep
│   │       │   └── paging/
│   │       │       └── .gitkeep
│   │       └── README.md
│   ├── core/
│   │   ├── include/
│   │   │   └── minios/
│   │   │       └── core/
│   │   │           ├── config.hpp
│   │   │           └── panic.hpp
│   │   ├── src/
│   │   │   └── .gitkeep
│   │   └── README.md
│   ├── deadlock/
│   │   ├── include/
│   │   │   └── minios/
│   │   │       └── deadlock/
│   │   │           └── .gitkeep
│   │   ├── src/
│   │   │   └── .gitkeep
│   │   └── README.md
│   ├── debug/
│   │   ├── include/
│   │   │   └── minios/
│   │   │       └── debug/
│   │   │           └── log.hpp
│   │   ├── src/
│   │   │   └── .gitkeep
│   │   └── README.md
│   ├── drivers/
│   │   ├── keyboard/
│   │   │   └── .gitkeep
│   │   ├── terminal/
│   │   │   └── .gitkeep
│   │   ├── timer/
│   │   │   └── .gitkeep
│   │   └── README.md
│   ├── fs/
│   │   ├── ramfs/
│   │   │   └── .gitkeep
│   │   ├── vfs/
│   │   │   └── .gitkeep
│   │   └── README.md
│   ├── ipc/
│   │   ├── include/
│   │   │   └── minios/
│   │   │       └── ipc/
│   │   │           └── .gitkeep
│   │   ├── src/
│   │   │   └── .gitkeep
│   │   └── README.md
│   ├── memory/
│   │   ├── heap/
│   │   │   └── .gitkeep
│   │   ├── include/
│   │   │   └── minios/
│   │   │       └── memory/
│   │   │           └── metrics.hpp
│   │   ├── physical/
│   │   │   └── .gitkeep
│   │   ├── replacement/
│   │   │   └── .gitkeep
│   │   ├── src/
│   │   │   └── .gitkeep
│   │   ├── virtual/
│   │   │   └── .gitkeep
│   │   └── README.md
│   ├── monitor/
│   │   ├── include/
│   │   │   └── minios/
│   │   │       └── monitor/
│   │   │           └── .gitkeep
│   │   ├── src/
│   │   │   └── commands/
│   │   │       └── .gitkeep
│   │   └── README.md
│   ├── process/
│   │   ├── include/
│   │   │   └── minios/
│   │   │       └── process/
│   │   │           └── process.hpp
│   │   ├── src/
│   │   │   └── .gitkeep
│   │   └── README.md
│   ├── scheduler/
│   │   ├── include/
│   │   │   └── minios/
│   │   │       └── scheduler/
│   │   │           ├── metrics.hpp
│   │   │           ├── scheduler.hpp
│   │   │           └── scheduler_policy.hpp
│   │   ├── src/
│   │   │   └── policies/
│   │   │       └── .gitkeep
│   │   └── README.md
│   ├── sync/
│   │   ├── include/
│   │   │   └── minios/
│   │   │       └── sync/
│   │   │           └── metrics.hpp
│   │   ├── src/
│   │   │   └── .gitkeep
│   │   └── README.md
│   └── syscall/
│       ├── include/
│       │   └── minios/
│       │       └── syscall/
│       │           └── metrics.hpp
│       ├── src/
│       │   └── .gitkeep
│       └── README.md
├── scripts/
│   ├── build-image.sh
│   ├── check-format.py
│   ├── check-lint.py
│   ├── debug-qemu.sh
│   └── run-qemu.sh
├── shared/
│   └── include/
│       └── minios/
│           └── boot/
│               └── boot_info.hpp
├── tests/
│   ├── contracts/
│   │   └── boot_contract.cpp
│   ├── integration/
│   │   └── .gitkeep
│   ├── memory/
│   │   └── .gitkeep
│   ├── scheduler/
│   │   └── .gitkeep
│   ├── sync/
│   │   └── .gitkeep
│   ├── syscall/
│   │   └── .gitkeep
│   └── README.md
├── third_party/
│   └── README.md
├── user/
│   ├── programs/
│   │   └── demos/
│   │       └── .gitkeep
│   ├── shell/
│   │   └── .gitkeep
│   └── README.md
├── .clang-format
├── .clang-tidy
├── .gitignore
├── .pre-commit-config.yaml
├── .ruff.toml
├── AGENTS.md
├── CLAUDE.md
├── CMakeLists.txt
├── CONTRIBUTING.md
├── Makefile
├── MiniOS_AGENT_GUIDELINES.md
├── README.md
└── linker.ld
```
