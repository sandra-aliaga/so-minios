#!/usr/bin/env python3
"""Ejecuta MiniOS con una CPU, UEFI y consola serie."""

import argparse
import os
import shutil
import subprocess
from pathlib import Path

from prepare_image import prepare_image

ROOT = Path(__file__).resolve().parent.parent


def find_firmware():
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


def qemu_command(build_dir: Path, esp: Path, variables_path: Path):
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
    # El disco FAT virtual necesita temporales; mantenerlos dentro de build.
    temporary = build_dir / "qemu-tmp"
    temporary.mkdir(parents=True, exist_ok=True)
    environment = os.environ.copy()
    environment["TMPDIR"] = str(temporary.resolve())
    return environment


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--build-dir", type=Path, default=ROOT / "build")
    parser.add_argument("--mode", choices=("normal", "shell"), default="normal")
    parser.add_argument("--debug", action="store_true")
    args = parser.parse_args()
    esp = prepare_image(
        args.build_dir / f"kernel-{args.mode}.elf",
        args.build_dir,
        args.build_dir / ("esp" if args.mode == "normal" else "esp-shell"),
    )
    command = qemu_command(args.build_dir, esp, args.build_dir / "OVMF_VARS.fd")
    if args.debug:
        command += ["-S", "-gdb", "tcp:127.0.0.1:1234"]
        print(
            f"GDB: cargar {args.build_dir / f'kernel-{args.mode}.elf'} y conectar a localhost:1234",
            flush=True,
        )
    try:
        return subprocess.run(command, env=qemu_environment(args.build_dir), check=False).returncode
    except KeyboardInterrupt:
        return 0


if __name__ == "__main__":
    raise SystemExit(main())
