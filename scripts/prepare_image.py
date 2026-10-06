#!/usr/bin/env python3
"""Prepara una carpeta EFI que QEMU presenta como disco FAT virtual."""

import argparse
import hashlib
import json
import shutil
import tarfile
import urllib.request
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent


def prepare_image(kernel: Path, build_dir: Path, esp: Path):
    if not kernel.is_file():
        raise FileNotFoundError(f"Falta el ELF: {kernel}. Ejecutar make kernel.")
    manifest = json.loads((ROOT / "boot/limine/artifacts.json").read_text())
    cache = build_dir / "limine"
    cache.mkdir(parents=True, exist_ok=True)
    archive_path = cache / "limine-binary.tar.gz"
    if not archive_path.is_file():
        temporary = cache / "download.tmp"
        with urllib.request.urlopen(manifest["url"], timeout=60) as response:
            with temporary.open("wb") as output:
                shutil.copyfileobj(response, output)
        temporary.replace(archive_path)
    actual = hashlib.sha256(archive_path.read_bytes()).hexdigest()
    if actual != manifest["sha256"]:
        raise ValueError("SHA256 de Limine incorrecto; no se usará el archivo descargado")
    efi = esp / "EFI/BOOT"
    efi.mkdir(parents=True, exist_ok=True)
    (esp / "boot").mkdir(exist_ok=True)
    with tarfile.open(archive_path) as archive:
        member = archive.getmember(manifest["efi_member"])
        if not member.isfile():
            raise ValueError("BOOTX64.EFI no es un archivo regular")
        with archive.extractfile(member) as source:
            with (efi / "BOOTX64.EFI").open("wb") as output:
                shutil.copyfileobj(source, output)
    shutil.copy2(kernel, esp / "boot/kernel.elf")
    shutil.copy2(ROOT / "boot/limine/limine.conf", efi / "limine.conf")
    return esp


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--build-dir", type=Path, default=ROOT / "build")
    parser.add_argument("--kernel", type=Path)
    parser.add_argument("--esp", type=Path)
    args = parser.parse_args()
    kernel = args.kernel or args.build_dir / "kernel-normal.elf"
    esp = args.esp or args.build_dir / "esp"
    prepare_image(kernel, args.build_dir, esp)
    print(f"Carpeta EFI preparada: {esp}")


if __name__ == "__main__":
    main()
