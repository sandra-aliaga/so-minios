#!/usr/bin/env python3
"""Prueba entrada real y rechazo controlado del contrato en QEMU/UEFI."""

import argparse
import shutil
import subprocess
import time
from pathlib import Path

from prepare_image import prepare_image
from qemu import ROOT, qemu_command, qemu_environment
from shell_session import STEPS, advance

# Modos implementados dentro de limine_adapter.cpp (pruebas negativas del adaptador Limine).
LIMINE_ONLY_MODES = ("bad_magic", "bad_map", "exception")

CASES = {
    "compare": (
        "MINIOS_SCHED_COMPARE_OK policies=3 fcfs_preempt=0 rr_preempt=real "
        "lottery_seed=fixed convoy=observed",
    ),
    "sync": (
        "MINIOS_SYNC_OK tasks=3 counter=12 fifo=ok block=real wake=ok ownership=ok reclaimed=ok",
    ),
    "deadlock": ("MINIOS_DEADLOCK_OK detected=1 incomplete=0 cycle=2 tasks=2",),
    "shell": ("MINIOS_BOOT_OK", "MINIOS_SHELL_OK cpl=3 exited=1 faults=0 reclaimed=ok"),
    "syscalls": (
        "MINIOS_SYSCALL_USER_OK",
        "MINIOS_SYSCALL_OK services=6 cpl=3 read=real write=real buffers=ok "
        "errors=ok exit=ok reclaimed=ok",
    ),
    "threads": (
        "MINIOS_BOOT_OK",
        "MINIOS_USER_THREADS_OK processes=2 threads=2 cpl=3 shared=ok isolated=ok "
        "stacks=ok preempt=ok fault=local lifetime=ok reclaimed=ok",
    ),
    "observe": (
        "MINIOS_BOOT_OK",
        "MINIOS_OBSERVE_OK tasks=2 snapshots=8 dispatches=5 block=ok wake=ok pages=ok errors=ok",
    ),
    "user_mode": (
        "MINIOS_BOOT_OK",
        "MINIOS_USER_CALL_OK cpl=3 registers=ok flags=ok unknown=ok returned=1",
        "MINIOS_USER_FAULT_OK null=ok supervisor=ok readonly=ok nx=ok "
        "privileged=ok ud2=ok bad_stack=ok kernel_alive=1",
    ),
    "cooperative": (
        "MINIOS_BOOT_OK",
        "MINIOS_SCHED_COOP_OK tasks=2 turns=8 block=ok wake=ok idle=ok exited=2",
    ),
    "preemptive": (
        "MINIOS_BOOT_OK",
        "MINIOS_PREEMPT_OK tasks=2 no_yield=1 registers=ok states=ok exited=2",
    ),
    "context": (
        "MINIOS_BOOT_OK",
        "MINIOS_MEMORY_SWITCH_OK",
        "MINIOS_BOOT_MEMORY_RECLAIM_OK",
        "MINIOS_PHYSICAL_ALLOCATOR_OK",
        "MINIOS_CONTEXT_OK tasks=2 turns=16 dispatches=18 registers=ok "
        "if=0 df=0 stack=ok returned=2",
    ),
    "normal": (
        "MINIOS_BSS_ZERO",
        "BootInfo version=1 bytes=128",
        "MINIOS_BOOT_OK",
        "MINIOS_IRQ_READY",
        "MINIOS_MEMORY_SWITCH_OK",
        "MINIOS_MEMORY_PERMISSIONS_OK page_bytes=4096 guard=1",
        "MINIOS_BOOT_MEMORY_RECLAIM_OK",
        "MINIOS_PHYSICAL_ALLOCATOR_OK",
        "MINIOS_IRQ_REGISTERS_OK",
        "MINIOS_TIMER_OK ticks=10 hz=100 stopped=1",
    ),
    "bad_magic": ("MINIOS_BOOT_REJECTED", "Identificación o versión de BootInfo inválida"),
    "bad_map": ("MINIOS_BOOT_REJECTED", "Mapa sin reserva BootloaderReclaimable"),
    "protection": (
        "MINIOS_IRQ_READY",
        "MINIOS_MEMORY_SWITCH_OK",
        "MINIOS_BOOT_MEMORY_RECLAIM_OK",
        "MINIOS_EXCEPTION vector=13",
        " rip=",
        "Excepción temprana irrecuperable",
    ),
    "nmi": (
        "MINIOS_IRQ_READY",
        "MINIOS_MEMORY_SWITCH_OK",
        "MINIOS_BOOT_MEMORY_RECLAIM_OK",
        "MINIOS_EXCEPTION vector=2",
        " rip=",
        "Excepción temprana irrecuperable",
    ),
    "page_fault": (
        "MINIOS_MEMORY_SWITCH_OK",
        "MINIOS_BOOT_MEMORY_RECLAIM_OK",
        "MINIOS_EXCEPTION vector=14",
        "address=0x0000000000000000",
        "Excepción temprana irrecuperable",
    ),
    "exception": ("MINIOS_EXCEPTION vector=6", "Excepción temprana irrecuperable"),
}


def prepare_custom_esp(kernel: Path, build_dir: Path, esp: Path) -> Path:
    """Prepara una carpeta EFI limpia con el bootloader UEFI propio y el ELF del kernel."""
    efi_binary = build_dir / "custom/BOOTX64.EFI"
    if not efi_binary.is_file():
        raise FileNotFoundError(
            f"Falta el loader propio: {efi_binary}. Ejecutar make bootloader-custom."
        )
    if not kernel.is_file():
        raise FileNotFoundError(f"Falta el ELF del kernel: {kernel}")
    if esp.exists():
        shutil.rmtree(esp)
    efi_dir = esp / "EFI/BOOT"
    boot_dir = esp / "boot"
    efi_dir.mkdir(parents=True, exist_ok=True)
    boot_dir.mkdir(parents=True, exist_ok=True)
    shutil.copy2(efi_binary, efi_dir / "BOOTX64.EFI")
    shutil.copy2(kernel, boot_dir / "kernel.elf")
    return esp


def expected_markers(mode: str, loader: str) -> tuple[str, ...]:
    """Devuelve los marcadores exigidos para cada modo según la ruta de arranque."""
    markers = CASES[mode]
    if loader != "custom":
        return markers
    adapted = tuple(
        "MINIOS_LOADER_ELF" if marker == "MINIOS_BSS_ZERO" else marker for marker in markers
    )
    return ("MINIOS_LOADER_HANDOFF", *adapted)


def run_case(build_dir: Path, mode: str, timeout: float, loader: str = "custom"):
    case_dir = build_dir / "smoke" / (f"custom/{mode}" if loader == "custom" else mode)
    kernel = build_dir / f"kernel-{mode}.elf"
    esp = (
        prepare_custom_esp(kernel, build_dir, case_dir / "esp")
        if loader == "custom"
        else prepare_image(kernel, build_dir, case_dir / "esp")
    )
    command = qemu_command(build_dir, esp, case_dir / "OVMF_VARS.fd")
    log = case_dir / "serial.log"
    markers = expected_markers(mode, loader)
    with log.open("wb") as output:
        process = subprocess.Popen(
            command,
            stdout=output,
            stderr=subprocess.STDOUT,
            env=qemu_environment(build_dir),
            stdin=subprocess.PIPE if mode in ("syscalls", "shell") else None,
        )
        deadline = time.monotonic() + timeout
        passed = False
        input_sent = False
        shell_step, shell_cursor = 0, 0
        try:
            while time.monotonic() < deadline:
                text = log.read_text(errors="replace")
                if mode == "syscalls" and not input_sent and "MINIOS_SYSCALL_INPUT_READY" in text:
                    process.stdin.write(b"Z")
                    process.stdin.flush()
                    input_sent = True
                if mode == "shell":
                    shell_step, shell_cursor = advance(process, text, shell_step, shell_cursor)
                if all(marker in text for marker in markers):
                    if mode == "shell" and shell_step != len(STEPS) + 1:
                        raise RuntimeError("La shell terminó antes de completar sus comandos")
                    if mode in ("bad_magic", "bad_map", "exception") and "MINIOS_BOOT_OK" in text:
                        raise RuntimeError("El kernel aceptó datos que debía rechazar")
                    passed = True
                    break
                if process.poll() is not None:
                    break
                time.sleep(0.05)
        finally:
            if process.poll() is None:
                process.terminate()
                try:
                    process.wait(timeout=5)
                except subprocess.TimeoutExpired:
                    process.kill()
                    process.wait(timeout=5)
            if process.stdin is not None:
                process.stdin.close()
    if not passed:
        raise RuntimeError(
            f"Falló {mode} ({loader}); consultar {log}\n{log.read_text(errors='replace')}"
        )
    print(f"QEMU [{loader}] {mode}: correcto; log={log}", flush=True)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--build-dir", type=Path, default=ROOT / "build")
    parser.add_argument("--timeout", type=float, default=30)
    parser.add_argument("--loader", choices=("custom", "limine"), default="custom")
    args = parser.parse_args()
    for mode in CASES:
        if args.loader == "custom" and mode in LIMINE_ONLY_MODES:
            continue
        run_case(args.build_dir, mode, args.timeout, args.loader)


if __name__ == "__main__":
    main()
