#!/usr/bin/env python3
"""Prepara una carpeta EFI para el loader propio y ejecuta MiniOS en QEMU."""

import argparse
import os
import shutil
import subprocess
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent.parent


def find_firmware():
    """Localiza el par CODE/VARS de OVMF respetando las variables del entorno."""
    override_code = os.environ.get("MINIOS_OVMF_CODE")
    override_vars = os.environ.get("MINIOS_OVMF_VARS")
    if override_code or override_vars:
        if not override_code or not override_vars:
            raise ValueError("Configurar juntos MINIOS_OVMF_CODE y MINIOS_OVMF_VARS")
        pairs = [(Path(override_code), Path(override_vars))]
    else:
        pairs = [
            (
                Path("/usr/share/edk2/x64/OVMF_CODE.4m.fd"),
                Path("/usr/share/edk2/x64/OVMF_VARS.4m.fd"),
            ),
            (Path("/usr/share/OVMF/OVMF_CODE_4M.fd"), Path("/usr/share/OVMF/OVMF_VARS_4M.fd")),
            (Path("/usr/share/OVMF/OVMF_CODE.fd"), Path("/usr/share/OVMF/OVMF_VARS.fd")),
        ]
    for code, variables in pairs:
        if code.is_file() and variables.is_file():
            return code, variables
    raise FileNotFoundError("Falta OVMF: instalarlo o indicar MINIOS_OVMF_CODE y MINIOS_OVMF_VARS")


def prepare_custom_esp(efi_binary: Path, kernel: Path, esp: Path):
    """Copia BOOTX64.EFI propio y el ELF del kernel en una carpeta EFI limpia."""
    if not efi_binary.is_file():
        raise FileNotFoundError(
            f"Falta el loader propio: {efi_binary}. Ejecutar make bootloader-custom."
        )
    if not kernel.is_file():
        raise FileNotFoundError(f"Falta el ELF del kernel: {kernel}. Ejecutar make kernel.")

    efi_dir = esp / "EFI/BOOT"
    boot_dir = esp / "boot"
    efi_dir.mkdir(parents=True, exist_ok=True)
    boot_dir.mkdir(parents=True, exist_ok=True)
    shutil.copy2(efi_binary, efi_dir / "BOOTX64.EFI")
    shutil.copy2(kernel, boot_dir / "kernel.elf")
    return esp


def qemu_command(esp: Path, variables_path: Path):
    """Construye la línea de comandos QEMU acorde al perfil académico del proyecto."""
    code, template = find_firmware()
    variables_path.parent.mkdir(parents=True, exist_ok=True)
    shutil.copy2(template, variables_path)
    return [
        "qemu-system-x86_64",
        "-machine",
        "q35",
        "-accel",
        "tcg",
        "-cpu",
        "qemu64,+nx",
        "-smp",
        "1",
        "-m",
        "256M",
        "-display",
        "none",
        "-serial",
        "stdio",
        "-monitor",
        "none",
        "-no-reboot",
        "-no-shutdown",
        "-drive",
        f"if=pflash,format=raw,readonly=on,file={code}",
        "-drive",
        f"if=pflash,format=raw,file={variables_path}",
        "-drive",
        f"format=raw,file=fat:rw:{esp.resolve()}",
    ]


def qemu_environment(build_dir: Path):
    """Mantiene los temporales del disco FAT virtual dentro del directorio de compilación."""
    temporary = build_dir / "qemu-tmp"
    temporary.mkdir(parents=True, exist_ok=True)
    environment = os.environ.copy()
    environment["TMPDIR"] = str(temporary.resolve())
    return environment


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--build-dir", type=Path, default=ROOT / "build")
    parser.add_argument("--mode", default="normal")
    parser.add_argument("--kernel", type=Path)
    parser.add_argument("--efi-binary", type=Path)
    parser.add_argument("--esp", type=Path)
    parser.add_argument("--prepare-only", action="store_true")
    parser.add_argument("--debug", action="store_true")
    args = parser.parse_args()

    efi_binary = args.efi_binary or args.build_dir / "custom/BOOTX64.EFI"
    kernel = args.kernel or args.build_dir / f"kernel-{args.mode}.elf"
    default_esp_name = "esp-custom" if args.mode == "normal" else f"esp-custom-{args.mode}"
    esp = args.esp or args.build_dir / default_esp_name

    prepare_custom_esp(efi_binary, kernel, esp)
    print(f"Carpeta EFI (ruta propia) preparada: {esp}", flush=True)
    if args.prepare_only:
        return 0

    command = qemu_command(esp, args.build_dir / "OVMF_VARS_custom.fd")
    if args.debug:
        command += ["-S", "-gdb", "tcp:127.0.0.1:1234"]
        print(f"GDB: cargar {kernel} y conectar a localhost:1234", flush=True)

    try:
        result = subprocess.run(command, env=qemu_environment(args.build_dir), check=False)
        return result.returncode
    except KeyboardInterrupt:
        return 0


if __name__ == "__main__":
    raise SystemExit(main())
