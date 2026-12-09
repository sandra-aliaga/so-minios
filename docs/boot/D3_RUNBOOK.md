# Runbook D3: Integración y paridad de rutas de arranque

## 1. Objetivo

Demostrar que el mismo ejecutable ELF64 del kernel de MiniOS arranca tanto por la ruta Limine (A1) como por el bootloader UEFI propio (D1+D2), entregando un contrato `BootInfo` v1 equivalente y un estado de máquina válido (`_start` con `RDI` virtual HHDM, `RSP` alineado a 16 bytes, tablas de 4 niveles con NX y `LDTR` nulo).

## 2. Reproducción

Requisitos: compilador del kernel (`g++`/`cmake`/`make`), toolchain del loader propio (`clang` y `ld.lld`, ver [ADR-015](../decisions/ADR-015-custom-loader-toolchain.md)), `python3`, `qemu-system-x86_64` y `OVMF`.

### Ruta Limine (referencia actual)

```sh
make kernel
make run
```

### Ruta UEFI propia

```sh
make run-custom
```

Internamente ejecuta:

1. `make kernel` para generar y validar `build/kernel-normal.elf`.
2. `sh boot/custom/build.sh --build-dir build/custom` para generar `build/custom/BOOTX64.EFI`.
3. `python3 boot/custom/run.py --build-dir build --prepare-only` para armar `build/esp-custom/` con `EFI/BOOT/BOOTX64.EFI` y `boot/kernel.elf`.
4. `python3 boot/custom/run.py --build-dir build` para arrancar QEMU `q35`, TCG, `qemu64,+nx`, 1 CPU, 256 MiB, consola serie por `stdio` y OVMF mediante `pflash`.

Para probar otra variante ya compilada (por ejemplo `kernel-shell.elf` tras `cmake --build build --target kernel_shell`):

```sh
python3 boot/custom/run.py --build-dir build --mode shell
```

## 3. Comparación de paridad sobre `kernel-normal.elf`

Las direcciones físicas asignadas (`kernel_physical`, `BootInfo`) y el desplazamiento HHDM (`0xffff800000000000` en el loader propio frente al elegido por Limine) no tienen por qué coincidir entre ambas rutas: el contrato exige consistencia interna de los campos físicos, mapeo HHDM y permisos por segmento, no direcciones físicas idénticas.

### 3.1. Arranque vía Limine (`make run`)

Evidencia capturada en el mismo equipo y la misma sesión que 3.2:

```text
BdsDxe: loading Boot0002 "UEFI QEMU HARDDISK QM00001 " from PciRoot(0x0)/Pci(0x1F,0x2)/Sata(0x0,0xFFFF,0x0)
BdsDxe: starting Boot0002 "UEFI QEMU HARDDISK QM00001 " from PciRoot(0x0)/Pci(0x1F,0x2)/Sata(0x0,0xFFFF,0x0)
MINIOS_BSS_ZERO
[INFO] MiniOS: entrada al kernel validada
BootInfo version=1 bytes=128 regions=37
HHDM=0xffff800000000000 kernel_physical=0x0000000009d15000 kernel_bytes=356352
MINIOS_BOOT_OK
MINIOS_IRQ_READY
MINIOS_MEMORY_SWITCH_OK cr3=0x0000000000009000 rsp=0xfffffe0000004f98
MINIOS_MEMORY_PERMISSIONS_OK page_bytes=4096 guard=1
MINIOS_BOOT_MEMORY_RECLAIM_OK pages=11319 poisoned=1
MINIOS_PHYSICAL_ALLOCATOR_OK
MINIOS_IRQ_REGISTERS_OK
MINIOS_TIMER_OK ticks=10 hz=100 stopped=1
```

### 3.2. Arranque vía bootloader propio (`make run-custom`)

Evidencia capturada en Ubuntu 26.04 con `clang` 21.1.8, `ld.lld` 21.1.8, QEMU 10.2.1 y OVMF de la distribución:

```text
BdsDxe: loading Boot0002 "UEFI QEMU HARDDISK QM00001 " from PciRoot(0x0)/Pci(0x1F,0x2)/Sata(0x0,0xFFFF,0x0)
BdsDxe: starting Boot0002 "UEFI QEMU HARDDISK QM00001 " from PciRoot(0x0)/Pci(0x1F,0x2)/Sata(0x0,0xFFFF,0x0)

MINIOS_LOADER_START loader UEFI propio de MiniOS
MINIOS_LOADER_SEGMENT va=0xffffffff80000000 pa=0x000000000de19000 bytes=16647 w=0 x=1
MINIOS_LOADER_SEGMENT va=0xffffffff80005000 pa=0x000000000de1e000 bytes=3216 w=0 x=0
MINIOS_LOADER_SEGMENT va=0xffffffff80006000 pa=0x000000000de1f000 bytes=329489 w=1 x=0
MINIOS_LOADER_ELF segmentos=3 base=0x000000000de19000 bytes=356352 cero=328889
MINIOS_LOADER_MAP regiones=32 tablas=138
MINIOS_LOADER_HANDOFF hhdm=0xffff800000000000 rdi=0xffff80000e6ea000 entry=0xffffffff80000000
[INFO] MiniOS: entrada al kernel validada
BootInfo version=1 bytes=128 regions=32
HHDM=0xffff800000000000 kernel_physical=0x000000000de19000 kernel_bytes=356352
MINIOS_BOOT_OK
MINIOS_IRQ_READY
MINIOS_MEMORY_SWITCH_OK cr3=0x0000000000001000 rsp=0xfffffe0000004f98
MINIOS_MEMORY_PERMISSIONS_OK page_bytes=4096 guard=1
MINIOS_BOOT_MEMORY_RECLAIM_OK pages=11464 poisoned=1
MINIOS_PHYSICAL_ALLOCATOR_OK
MINIOS_IRQ_REGISTERS_OK
MINIOS_TIMER_OK ticks=10 hz=100 stopped=1
```

## 4. Variantes de usuario, shell y ejecución por la ruta propia

Además de `normal`, el loader propio arranca las once variantes restantes del kernel compiladas con el mismo perfil (capturadas en Ubuntu 26.04 con `clang` 21.1.8, `ld.lld` 21.1.8 y QEMU 10.2.1):

### 4.1. Shell C++ en CPL 3 (`shell`)

```text
MINIOS_LOADER_START loader UEFI propio de MiniOS
MINIOS_LOADER_SEGMENT va=0xffffffff80000000 pa=0x000000000dcf7000 bytes=26765 w=0 x=1
MINIOS_LOADER_SEGMENT va=0xffffffff80007000 pa=0x000000000dcfe000 bytes=6024 w=0 x=0
MINIOS_LOADER_SEGMENT va=0xffffffff80009000 pa=0x000000000dd00000 bytes=1401792 w=1 x=0
MINIOS_LOADER_ELF segmentos=3 base=0x000000000dcf7000 bytes=1441792 cero=1401152
MINIOS_LOADER_MAP regiones=32 tablas=138
MINIOS_LOADER_HANDOFF hhdm=0xffff800000000000 rdi=0xffff80000e6ea000 entry=0xffffffff80000000
[INFO] MiniOS: entrada al kernel validada
BootInfo version=1 bytes=128 regions=32
HHDM=0xffff800000000000 kernel_physical=0x000000000dcf7000 kernel_bytes=1441792
MINIOS_BOOT_OK
MINIOS_IRQ_READY
MINIOS_MEMORY_SWITCH_OK cr3=0x0000000000001000 rsp=0xfffffe0000004f98
MINIOS_MEMORY_PERMISSIONS_OK page_bytes=4096 guard=1
MINIOS_BOOT_MEMORY_RECLAIM_OK pages=11464 poisoned=1
MINIOS_PHYSICAL_ALLOCATOR_OK
MiniOS shell (CPL 3)
minios> help
Comandos: help | echo [texto...] | id | info | mem | sched | exit [0..255]
minios> id
pid=1 tid=1
minios> mem
paginas total=63595 libres=63442 asignadas=153
minios> exit 0
Salida: 0
MINIOS_SHELL_OK cpl=3 exited=1 faults=0 reclaimed=ok
```

### 4.2. Modo usuario, threads y syscalls (`user_mode`, `threads`, `syscalls`)

```text
MINIOS_LOADER_START loader UEFI propio de MiniOS
MINIOS_LOADER_SEGMENT va=0xffffffff80000000 pa=0x000000000de16000 bytes=17933 w=0 x=1
MINIOS_LOADER_SEGMENT va=0xffffffff80005000 pa=0x000000000de1b000 bytes=3765 w=0 x=0
MINIOS_LOADER_SEGMENT va=0xffffffff80006000 pa=0x000000000de1c000 bytes=329496 w=1 x=0
MINIOS_LOADER_ELF segmentos=3 base=0x000000000de16000 bytes=356352 cero=328896
MINIOS_LOADER_MAP regiones=32 tablas=138
MINIOS_LOADER_HANDOFF hhdm=0xffff800000000000 rdi=0xffff80000e6ea000 entry=0xffffffff80000000
[INFO] MiniOS: entrada al kernel validada
BootInfo version=1 bytes=128 regions=32
HHDM=0xffff800000000000 kernel_physical=0x000000000de16000 kernel_bytes=356352
MINIOS_BOOT_OK
MINIOS_IRQ_READY
MINIOS_MEMORY_SWITCH_OK cr3=0x0000000000001000 rsp=0xfffffe0000004f98
MINIOS_MEMORY_PERMISSIONS_OK page_bytes=4096 guard=1
MINIOS_BOOT_MEMORY_RECLAIM_OK pages=11464 poisoned=1
MINIOS_PHYSICAL_ALLOCATOR_OK
MINIOS_USER_CALL_OK cpl=3 registers=ok flags=ok unknown=ok returned=1
MINIOS_USER_FAULT_OK null=ok supervisor=ok readonly=ok nx=ok privileged=ok ud2=ok bad_stack=ok kernel_alive=1
```

```text
MINIOS_LOADER_START loader UEFI propio de MiniOS
MINIOS_LOADER_SEGMENT va=0xffffffff80000000 pa=0x000000000dcfa000 bytes=27292 w=0 x=1
MINIOS_LOADER_SEGMENT va=0xffffffff80007000 pa=0x000000000dd01000 bytes=3784 w=0 x=0
MINIOS_LOADER_SEGMENT va=0xffffffff80008000 pa=0x000000000dd02000 bytes=1401664 w=1 x=0
MINIOS_LOADER_ELF segmentos=3 base=0x000000000dcfa000 bytes=1437696 cero=1401024
MINIOS_LOADER_MAP regiones=32 tablas=138
MINIOS_LOADER_HANDOFF hhdm=0xffff800000000000 rdi=0xffff80000e6ea000 entry=0xffffffff80000000
[INFO] MiniOS: entrada al kernel validada
BootInfo version=1 bytes=128 regions=32
HHDM=0xffff800000000000 kernel_physical=0x000000000dcfa000 kernel_bytes=1437696
MINIOS_BOOT_OK
MINIOS_IRQ_READY
MINIOS_MEMORY_SWITCH_OK cr3=0x0000000000001000 rsp=0xfffffe0000004f98
MINIOS_MEMORY_PERMISSIONS_OK page_bytes=4096 guard=1
MINIOS_BOOT_MEMORY_RECLAIM_OK pages=11464 poisoned=1
MINIOS_PHYSICAL_ALLOCATOR_OK
MINIOS_USER_THREADS_OK processes=2 threads=2 cpl=3 shared=ok isolated=ok stacks=ok preempt=ok fault=local lifetime=ok reclaimed=ok
```

```text
MINIOS_LOADER_START loader UEFI propio de MiniOS
MINIOS_LOADER_SEGMENT va=0xffffffff80000000 pa=0x000000000dcf6000 bytes=28380 w=0 x=1
MINIOS_LOADER_SEGMENT va=0xffffffff80007000 pa=0x000000000dcfd000 bytes=4344 w=0 x=0
MINIOS_LOADER_SEGMENT va=0xffffffff80009000 pa=0x000000000dcff000 bytes=1401792 w=1 x=0
MINIOS_LOADER_ELF segmentos=3 base=0x000000000dcf6000 bytes=1441792 cero=1401152
MINIOS_LOADER_MAP regiones=32 tablas=138
MINIOS_LOADER_HANDOFF hhdm=0xffff800000000000 rdi=0xffff80000e6ea000 entry=0xffffffff80000000
[INFO] MiniOS: entrada al kernel validada
BootInfo version=1 bytes=128 regions=32
HHDM=0xffff800000000000 kernel_physical=0x000000000dcf6000 kernel_bytes=1441792
MINIOS_BOOT_OK
MINIOS_IRQ_READY
MINIOS_MEMORY_SWITCH_OK cr3=0x0000000000001000 rsp=0xfffffe0000004f98
MINIOS_MEMORY_PERMISSIONS_OK page_bytes=4096 guard=1
MINIOS_BOOT_MEMORY_RECLAIM_OK pages=11464 poisoned=1
MINIOS_PHYSICAL_ALLOCATOR_OK
MINIOS_SYSCALL_INPUT_READY
MINIOS_SYSCALL_USER_OK
MINIOS_SYSCALL_OK services=6 cpl=3 read=real write=real buffers=ok errors=ok exit=ok reclaimed=ok
```

### 4.3. Contextos, planificación y observación (`context`, `cooperative`, `preemptive`, `observe`)

```text
MINIOS_LOADER_START loader UEFI propio de MiniOS
MINIOS_LOADER_SEGMENT va=0xffffffff80000000 pa=0x000000000de0f000 bytes=17632 w=0 x=1
MINIOS_LOADER_SEGMENT va=0xffffffff80005000 pa=0x000000000de14000 bytes=3728 w=0 x=0
MINIOS_LOADER_SEGMENT va=0xffffffff80006000 pa=0x000000000de15000 bytes=362432 w=1 x=0
MINIOS_LOADER_ELF segmentos=3 base=0x000000000de0f000 bytes=389120 cero=361832
MINIOS_LOADER_MAP regiones=32 tablas=138
MINIOS_LOADER_HANDOFF hhdm=0xffff800000000000 rdi=0xffff80000e6ea000 entry=0xffffffff80000000
[INFO] MiniOS: entrada al kernel validada
BootInfo version=1 bytes=128 regions=32
HHDM=0xffff800000000000 kernel_physical=0x000000000de0f000 kernel_bytes=389120
MINIOS_BOOT_OK
MINIOS_IRQ_READY
MINIOS_MEMORY_SWITCH_OK cr3=0x0000000000001000 rsp=0xfffffe0000004f98
MINIOS_MEMORY_PERMISSIONS_OK page_bytes=4096 guard=1
MINIOS_BOOT_MEMORY_RECLAIM_OK pages=11464 poisoned=1
MINIOS_PHYSICAL_ALLOCATOR_OK
MINIOS_CONTEXT_OK tasks=2 turns=16 dispatches=18 registers=ok if=0 df=0 stack=ok returned=2
```

```text
MINIOS_LOADER_START loader UEFI propio de MiniOS
MINIOS_LOADER_SEGMENT va=0xffffffff80000000 pa=0x000000000dcfa000 bytes=27356 w=0 x=1
MINIOS_LOADER_SEGMENT va=0xffffffff80007000 pa=0x000000000dd01000 bytes=3696 w=0 x=0
MINIOS_LOADER_SEGMENT va=0xffffffff80008000 pa=0x000000000dd02000 bytes=1401664 w=1 x=0
MINIOS_LOADER_ELF segmentos=3 base=0x000000000dcfa000 bytes=1437696 cero=1401024
MINIOS_LOADER_MAP regiones=32 tablas=138
MINIOS_LOADER_HANDOFF hhdm=0xffff800000000000 rdi=0xffff80000e6ea000 entry=0xffffffff80000000
[INFO] MiniOS: entrada al kernel validada
BootInfo version=1 bytes=128 regions=32
HHDM=0xffff800000000000 kernel_physical=0x000000000dcfa000 kernel_bytes=1437696
MINIOS_BOOT_OK
MINIOS_IRQ_READY
MINIOS_MEMORY_SWITCH_OK cr3=0x0000000000001000 rsp=0xfffffe0000004f98
MINIOS_MEMORY_PERMISSIONS_OK page_bytes=4096 guard=1
MINIOS_BOOT_MEMORY_RECLAIM_OK pages=11464 poisoned=1
MINIOS_PHYSICAL_ALLOCATOR_OK
MINIOS_SCHED_COOP_OK tasks=2 turns=8 block=ok wake=ok idle=ok exited=2
MINIOS_RUNTIME dispatches=13 preemptions=0 idle_waits=2
```

```text
MINIOS_LOADER_START loader UEFI propio de MiniOS
MINIOS_LOADER_SEGMENT va=0xffffffff80000000 pa=0x000000000dcfa000 bytes=27356 w=0 x=1
MINIOS_LOADER_SEGMENT va=0xffffffff80007000 pa=0x000000000dd01000 bytes=3696 w=0 x=0
MINIOS_LOADER_SEGMENT va=0xffffffff80008000 pa=0x000000000dd02000 bytes=1401664 w=1 x=0
MINIOS_LOADER_ELF segmentos=3 base=0x000000000dcfa000 bytes=1437696 cero=1401024
MINIOS_LOADER_MAP regiones=32 tablas=138
MINIOS_LOADER_HANDOFF hhdm=0xffff800000000000 rdi=0xffff80000e6ea000 entry=0xffffffff80000000
[INFO] MiniOS: entrada al kernel validada
BootInfo version=1 bytes=128 regions=32
HHDM=0xffff800000000000 kernel_physical=0x000000000dcfa000 kernel_bytes=1437696
MINIOS_BOOT_OK
MINIOS_IRQ_READY
MINIOS_MEMORY_SWITCH_OK cr3=0x0000000000001000 rsp=0xfffffe0000004f98
MINIOS_MEMORY_PERMISSIONS_OK page_bytes=4096 guard=1
MINIOS_BOOT_MEMORY_RECLAIM_OK pages=11464 poisoned=1
MINIOS_PHYSICAL_ALLOCATOR_OK
MINIOS_PREEMPT_OK tasks=2 no_yield=1 registers=ok states=ok exited=2
MINIOS_RUNTIME dispatches=7 preemptions=4 idle_waits=0
```

```text
MINIOS_LOADER_START loader UEFI propio de MiniOS
MINIOS_LOADER_SEGMENT va=0xffffffff80000000 pa=0x000000000dce6000 bytes=37980 w=0 x=1
MINIOS_LOADER_SEGMENT va=0xffffffff8000a000 pa=0x000000000dcf0000 bytes=4144 w=0 x=0
MINIOS_LOADER_SEGMENT va=0xffffffff8000c000 pa=0x000000000dcf2000 bytes=1409248 w=1 x=0
MINIOS_LOADER_ELF segmentos=3 base=0x000000000dce6000 bytes=1462272 cero=1408608
MINIOS_LOADER_MAP regiones=32 tablas=138
MINIOS_LOADER_HANDOFF hhdm=0xffff800000000000 rdi=0xffff80000e6ea000 entry=0xffffffff80000000
[INFO] MiniOS: entrada al kernel validada
BootInfo version=1 bytes=128 regions=32
HHDM=0xffff800000000000 kernel_physical=0x000000000dce6000 kernel_bytes=1462272
MINIOS_BOOT_OK
MINIOS_IRQ_READY
MINIOS_MEMORY_SWITCH_OK cr3=0x0000000000001000 rsp=0xfffffe0000004f98
MINIOS_MEMORY_PERMISSIONS_OK page_bytes=4096 guard=1
MINIOS_BOOT_MEMORY_RECLAIM_OK pages=11464 poisoned=1
MINIOS_PHYSICAL_ALLOCATOR_OK
MINIOS_SNAPSHOT phase=baseline ticks=0 frequency_hz=100 timer_running=1 tasks=0
MINIOS_PAGES total=63590 free=63449 allocated=141 reclaimable=0
MINIOS_PROCESSES active=1 threads=0
MINIOS_STATES runnable=0 running=0 blocked=0 selections=0 policy=1 scheduler_runnable=0
MINIOS_EXECUTION dispatches=0 preemptions=0 yields=0 blocks=0 exits=0 idle_waits=0 user_faults=0
MINIOS_SNAPSHOT phase=ready ticks=0 frequency_hz=100 timer_running=1 tasks=2
MINIOS_PAGES total=63590 free=63448 allocated=142 reclaimable=0
MINIOS_PROCESSES active=1 threads=2
MINIOS_STATES runnable=2 running=0 blocked=0 selections=0 policy=1 scheduler_runnable=2
MINIOS_EXECUTION dispatches=0 preemptions=0 yields=0 blocks=0 exits=0 idle_waits=0 user_faults=0
MINIOS_TASK id=1 process=1 state=Runnable
MINIOS_TASK id=2 process=1 state=Runnable
MINIOS_SNAPSHOT phase=running ticks=1 frequency_hz=100 timer_running=1 tasks=2
MINIOS_PAGES total=63590 free=63448 allocated=142 reclaimable=0
MINIOS_PROCESSES active=1 threads=2
MINIOS_STATES runnable=1 running=1 blocked=0 selections=1 policy=1 scheduler_runnable=1
MINIOS_EXECUTION dispatches=1 preemptions=0 yields=0 blocks=0 exits=0 idle_waits=0 user_faults=0
MINIOS_TASK id=1 process=1 state=Running
MINIOS_TASK id=2 process=1 state=Runnable
MINIOS_SNAPSHOT phase=blocked ticks=1 frequency_hz=100 timer_running=1 tasks=2
MINIOS_PAGES total=63590 free=63448 allocated=142 reclaimable=0
MINIOS_PROCESSES active=1 threads=2
MINIOS_STATES runnable=0 running=1 blocked=1 selections=2 policy=1 scheduler_runnable=0
MINIOS_EXECUTION dispatches=2 preemptions=0 yields=0 blocks=1 exits=0 idle_waits=0 user_faults=0
MINIOS_TASK id=1 process=1 state=Blocked
MINIOS_TASK id=2 process=1 state=Running
MINIOS_SNAPSHOT phase=woken ticks=1 frequency_hz=100 timer_running=1 tasks=2
MINIOS_PAGES total=63590 free=63448 allocated=142 reclaimable=0
MINIOS_PROCESSES active=1 threads=2
MINIOS_STATES runnable=1 running=1 blocked=0 selections=3 policy=1 scheduler_runnable=1
MINIOS_EXECUTION dispatches=3 preemptions=0 yields=1 blocks=1 exits=0 idle_waits=0 user_faults=0
MINIOS_TASK id=1 process=1 state=Running
MINIOS_TASK id=2 process=1 state=Runnable
MINIOS_SNAPSHOT phase=sleeping ticks=1 frequency_hz=100 timer_running=1 tasks=2
MINIOS_PAGES total=63590 free=63448 allocated=142 reclaimable=0
MINIOS_PROCESSES active=1 threads=2
MINIOS_STATES runnable=0 running=1 blocked=1 selections=4 policy=1 scheduler_runnable=0
MINIOS_EXECUTION dispatches=4 preemptions=0 yields=1 blocks=2 exits=0 idle_waits=0 user_faults=0
MINIOS_TASK id=1 process=1 state=Blocked
MINIOS_TASK id=2 process=1 state=Running
MINIOS_SNAPSHOT phase=awake ticks=3 frequency_hz=100 timer_running=1 tasks=1
MINIOS_PAGES total=63590 free=63448 allocated=142 reclaimable=0
MINIOS_PROCESSES active=1 threads=1
MINIOS_STATES runnable=0 running=1 blocked=0 selections=5 policy=1 scheduler_runnable=0
MINIOS_EXECUTION dispatches=5 preemptions=0 yields=1 blocks=2 exits=1 idle_waits=2 user_faults=0
MINIOS_TASK id=1 process=1 state=Running
MINIOS_SNAPSHOT phase=finished ticks=3 frequency_hz=100 timer_running=0 tasks=0
MINIOS_PAGES total=63590 free=63449 allocated=141 reclaimable=0
MINIOS_PROCESSES active=0 threads=0
MINIOS_STATES runnable=0 running=0 blocked=0 selections=5 policy=1 scheduler_runnable=0
MINIOS_EXECUTION dispatches=5 preemptions=0 yields=1 blocks=2 exits=2 idle_waits=2 user_faults=0
MINIOS_OBSERVE_OK tasks=2 snapshots=8 dispatches=5 block=ok wake=ok pages=ok errors=ok
```

### 4.4. Excepciones tempranas (`protection`, `nmi`, `page_fault`)

En `protection`, el kernel carga el selector `0xdead` (bit `TI = 1`) esperando `#GP` (`vector=13`). Para evitar que la CPU lea una LDT heredada del firmware y genere `#PF`, `boot/custom/src/transfer.c` anula `LDTR` con `lldt` antes del salto.

```text
MINIOS_LOADER_START loader UEFI propio de MiniOS
MINIOS_LOADER_SEGMENT va=0xffffffff80000000 pa=0x000000000de19000 bytes=16647 w=0 x=1
MINIOS_LOADER_SEGMENT va=0xffffffff80005000 pa=0x000000000de1e000 bytes=3216 w=0 x=0
MINIOS_LOADER_SEGMENT va=0xffffffff80006000 pa=0x000000000de1f000 bytes=329489 w=1 x=0
MINIOS_LOADER_ELF segmentos=3 base=0x000000000de19000 bytes=356352 cero=328889
MINIOS_LOADER_MAP regiones=32 tablas=138
MINIOS_LOADER_HANDOFF hhdm=0xffff800000000000 rdi=0xffff80000e6ea000 entry=0xffffffff80000000
[INFO] MiniOS: entrada al kernel validada
BootInfo version=1 bytes=128 regions=32
HHDM=0xffff800000000000 kernel_physical=0x000000000de19000 kernel_bytes=356352
MINIOS_BOOT_OK
MINIOS_IRQ_READY
MINIOS_MEMORY_SWITCH_OK cr3=0x0000000000001000 rsp=0xfffffe0000004f98
MINIOS_MEMORY_PERMISSIONS_OK page_bytes=4096 guard=1
MINIOS_BOOT_MEMORY_RECLAIM_OK pages=11464 poisoned=1
MINIOS_PHYSICAL_ALLOCATOR_OK

MINIOS_EXCEPTION vector=13 error=0x000000000000deac address=0x0000000000000000 rip=0xffffffff80000891
[FATAL] Excepción temprana irrecuperable
```

```text
MINIOS_LOADER_START loader UEFI propio de MiniOS
MINIOS_LOADER_SEGMENT va=0xffffffff80000000 pa=0x000000000de19000 bytes=16647 w=0 x=1
MINIOS_LOADER_SEGMENT va=0xffffffff80005000 pa=0x000000000de1e000 bytes=3216 w=0 x=0
MINIOS_LOADER_SEGMENT va=0xffffffff80006000 pa=0x000000000de1f000 bytes=329489 w=1 x=0
MINIOS_LOADER_ELF segmentos=3 base=0x000000000de19000 bytes=356352 cero=328889
MINIOS_LOADER_MAP regiones=32 tablas=138
MINIOS_LOADER_HANDOFF hhdm=0xffff800000000000 rdi=0xffff80000e6ea000 entry=0xffffffff80000000
[INFO] MiniOS: entrada al kernel validada
BootInfo version=1 bytes=128 regions=32
HHDM=0xffff800000000000 kernel_physical=0x000000000de19000 kernel_bytes=356352
MINIOS_BOOT_OK
MINIOS_IRQ_READY
MINIOS_MEMORY_SWITCH_OK cr3=0x0000000000001000 rsp=0xfffffe0000004f98
MINIOS_MEMORY_PERMISSIONS_OK page_bytes=4096 guard=1
MINIOS_BOOT_MEMORY_RECLAIM_OK pages=11464 poisoned=1
MINIOS_PHYSICAL_ALLOCATOR_OK

MINIOS_EXCEPTION vector=2 error=0x0000000000000000 address=0x0000000000000000 rip=0xffffffff80000896
[FATAL] Excepción temprana irrecuperable
```

```text
MINIOS_LOADER_START loader UEFI propio de MiniOS
MINIOS_LOADER_SEGMENT va=0xffffffff80000000 pa=0x000000000de19000 bytes=16647 w=0 x=1
MINIOS_LOADER_SEGMENT va=0xffffffff80005000 pa=0x000000000de1e000 bytes=3280 w=0 x=0
MINIOS_LOADER_SEGMENT va=0xffffffff80006000 pa=0x000000000de1f000 bytes=329489 w=1 x=0
MINIOS_LOADER_ELF segmentos=3 base=0x000000000de19000 bytes=356352 cero=328889
MINIOS_LOADER_MAP regiones=32 tablas=138
MINIOS_LOADER_HANDOFF hhdm=0xffff800000000000 rdi=0xffff80000e6ea000 entry=0xffffffff80000000
[INFO] MiniOS: entrada al kernel validada
BootInfo version=1 bytes=128 regions=32
HHDM=0xffff800000000000 kernel_physical=0x000000000de19000 kernel_bytes=356352
MINIOS_BOOT_OK
MINIOS_IRQ_READY
MINIOS_MEMORY_SWITCH_OK cr3=0x0000000000001000 rsp=0xfffffe0000004f98
MINIOS_MEMORY_PERMISSIONS_OK page_bytes=4096 guard=1
MINIOS_BOOT_MEMORY_RECLAIM_OK pages=11464 poisoned=1
MINIOS_PHYSICAL_ALLOCATOR_OK

MINIOS_EXCEPTION vector=14 error=0x0000000000000000 address=0x0000000000000000 rip=0xffffffff80001dac
[FATAL] Excepción temprana irrecuperable
```

## 5. Pruebas negativas propias

Los casos `bad_magic`, `bad_map` y `exception` de `make smoke` inyectan sus fallos dentro del adaptador de Limine; por la ruta propia ese mismo binario `kernel-normal.elf` arranca con normalidad. La ruta UEFI propia valida rechazos por separado en dos niveles:

1. **Rechazo de ELF inválido (D1):** `boot/custom/src/elf_image.c` (`check_header` y `measure_image`) rechaza cabeceras sin firma ELF, ELF32, big endian, `ET_DYN`, arquitectura distinta de x86-64 o alineaciones inválidas emitiendo `MINIOS_LOADER_REJECT <motivo>` por COM1 y devolviendo `kLoaderBadElf` (ver casos en [D1_RUNBOOK.md](D1_RUNBOOK.md)).
2. **Rechazo de contrato `BootInfo` (D2/D3):** `boot/custom/src/transfer.c` incluye dos banderas de compilación condicional (`LOADER_BAD_MAGIC` y `LOADER_BAD_MAP`) para corromper `info->magic` o marcar como `kMemoryUsable` el bloque de descriptores antes de entregar `BootInfo` al kernel y comprobar que responde `MINIOS_BOOT_REJECTED`.

Ejemplo de compilación de `transfer.c` con rechazo condicional (usando los mismos flags que `boot/custom/build.sh`):

```sh
clang -target x86_64-unknown-windows -ffreestanding -fno-stack-protector -fshort-wchar \
  -mno-red-zone -mno-stack-arg-probe -O1 -Wall -Wextra -Wpedantic -std=c17 \
  -DLOADER_BAD_MAGIC -I boot/custom/include -c boot/custom/src/transfer.c -o build/custom/transfer.o
```

*(Sustituir `-DLOADER_BAD_MAGIC` por `-DLOADER_BAD_MAP` para probar el mapa sin reserva).*

## 6. Límites conocidos

- No se publica framebuffer (`framebuffer` completo en cero).
- No se publica tabla RSDP de ACPI (`rsdp_address = 0`).
- La ruta propia está probada únicamente en QEMU (`q35`, TCG, una CPU con `+nx`) bajo firmware OVMF.
- El consumidor actual del kernel admite hasta 512 regiones de memoria.
- Queda por evaluar si el requisito de `LDTR = 0` detectado en `protection` se incorpora explícitamente en [bootloader_kernel_contract.md](bootloader_kernel_contract.md).
