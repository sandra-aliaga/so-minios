#!/usr/bin/env python3
"""Comprueba que el ELF generado respeta el contrato de carga de MiniOS."""

import argparse
import struct
from pathlib import Path

HEADER = struct.Struct("<16sHHIQQQIHHHHHH")
PROGRAM = struct.Struct("<IIQQQQQQ")
BASE = 0xFFFFFFFF80000000


def check_elf(path: Path):
    data = path.read_bytes()
    fields = HEADER.unpack_from(data)
    ident, file_type, machine, version, entry, phoff, _, _, header_size, phsize, phcount = fields[
        :11
    ]
    if ident[:6] != b"\x7fELF\x02\x01" or (file_type, machine, version) != (2, 62, 1):
        raise ValueError("Se requiere ELF64 little-endian ET_EXEC x86-64")
    if header_size != HEADER.size or phsize != PROGRAM.size or phcount == 0:
        raise ValueError("Tamaños de headers ELF inválidos")
    if phoff + phcount * phsize > len(data):
        raise ValueError("Program headers fuera del archivo")
    segments = []
    for index in range(phcount):
        kind, flags, offset, virtual, _, file_size, memory_size, alignment = PROGRAM.unpack_from(
            data, phoff + index * phsize
        )
        if kind in (2, 3):
            raise ValueError("No se permite carga dinámica ni intérprete")
        if kind != 1:
            continue
        if alignment != 4096 or virtual % 4096 != offset % 4096:
            raise ValueError("Segmento sin alineación de página correcta")
        if not memory_size or file_size > memory_size or offset + file_size > len(data):
            raise ValueError("Tamaño de segmento inválido")
        if virtual < BASE or virtual + memory_size > 0xFFFFFFFFFFFFFFFF:
            raise ValueError("Segmento fuera de la ventana del kernel")
        if flags & 3 == 3 or flags & 4 == 0:
            raise ValueError("Permisos W+X o segmento no legible")
        segments.append((virtual, virtual + memory_size, flags, file_size, memory_size))
    segments.sort()
    if not segments or segments[0][0] != BASE:
        raise ValueError("La primera dirección PT_LOAD no es la base acordada")
    previous_end = BASE
    for start, end, _, _, _ in segments:
        if start < previous_end:
            raise ValueError("Segmentos comparten páginas")
        previous_end = (end + 4095) & ~4095
    if not any(start <= entry < end and flags & 1 for start, end, flags, _, _ in segments):
        raise ValueError("La entrada no está en un segmento ejecutable")
    if not any(memory > size for _, _, _, size, memory in segments):
        raise ValueError("La prueba requiere .bss sin datos iniciales en el archivo")
    print(f"ELF válido: {path.name}, entrada={entry:#x}, segmentos={len(segments)}")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("elf", type=Path)
    args = parser.parse_args()
    check_elf(args.elf)


if __name__ == "__main__":
    main()
