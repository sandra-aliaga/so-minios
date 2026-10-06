# Árbol del repositorio

Se excluyen compilaciones, binarios descargados, cachés y directorios protegidos del entorno.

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
│       ├── README.md
│       ├── artifacts.json
│       └── limine.conf
├── docs/
│   ├── architecture/
│   │   ├── dependencies.md
│   │   ├── diagrams.md
│   │   ├── module_template.md
│   │   └── overview.md
│   ├── boot/
│   │   ├── A1_RUNBOOK.md
│   │   ├── boot_protocol.md
│   │   └── bootloader_kernel_contract.md
│   ├── decisions/
│   │   ├── ADR-001-kernel-architecture.md
│   │   ├── ADR-002-boot-protocol.md
│   │   ├── ADR-003-policy-mechanism-separation.md
│   │   ├── ADR-004-academic-boot-profile.md
│   │   ├── ADR-005-a1-build-and-diagnostics.md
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
│   │       │               ├── .gitkeep
│   │       │               ├── cpu.hpp
│   │       │               ├── early_exceptions.hpp
│   │       │               └── io.hpp
│   │       ├── src/
│   │       │   ├── boot/
│   │       │   │   ├── .gitkeep
│   │       │   │   ├── entry.S
│   │       │   │   └── limine_adapter.cpp
│   │       │   ├── cpu/
│   │       │   │   └── .gitkeep
│   │       │   ├── gdt/
│   │       │   │   └── .gitkeep
│   │       │   ├── interrupts/
│   │       │   │   ├── .gitkeep
│   │       │   │   ├── early_exceptions.S
│   │       │   │   └── early_exceptions.cpp
│   │       │   └── paging/
│   │       │       └── .gitkeep
│   │       └── README.md
│   ├── core/
│   │   ├── include/
│   │   │   └── minios/
│   │   │       └── core/
│   │   │           ├── boot.hpp
│   │   │           ├── boot_validation.hpp
│   │   │           ├── config.hpp
│   │   │           └── panic.hpp
│   │   ├── src/
│   │   │   ├── .gitkeep
│   │   │   ├── boot_validation.cpp
│   │   │   ├── kernel_entry.cpp
│   │   │   ├── panic.cpp
│   │   │   └── runtime.cpp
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
│   │   │   ├── .gitkeep
│   │   │   └── log.cpp
│   │   └── README.md
│   ├── drivers/
│   │   ├── keyboard/
│   │   │   └── .gitkeep
│   │   ├── terminal/
│   │   │   ├── include/
│   │   │   │   └── minios/
│   │   │   │       └── drivers/
│   │   │   │           └── serial.hpp
│   │   │   ├── src/
│   │   │   │   └── serial.cpp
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
│   ├── __pycache__/
│   │   ├── prepare_image.cpython-314.pyc
│   │   └── qemu.cpython-314.pyc
│   ├── build-image.sh
│   ├── check-elf.py
│   ├── check-format.py
│   ├── check-lint.py
│   ├── debug-qemu.sh
│   ├── prepare_image.py
│   ├── qemu.py
│   ├── run-qemu.sh
│   └── smoke-qemu.py
├── shared/
│   └── include/
│       └── minios/
│           └── boot/
│               └── boot_info.hpp
├── tests/
│   ├── contracts/
│   │   ├── boot_contract.cpp
│   │   └── boot_validation.cpp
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
│   ├── limine/
│   │   ├── LICENSE
│   │   ├── README.md
│   │   └── limine.h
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
