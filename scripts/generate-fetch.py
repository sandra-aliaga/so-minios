#!/usr/bin/env python3
"""Genera la cabecera C++17 con los recursos ASCII/UTF-8 del banner de arranque."""

import argparse
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent


def read_lines(path: Path) -> list[str]:
    """Lee líneas UTF-8 sin saltos finales; devuelve lista vacía si falta o está vacío."""
    if not path.is_file():
        return []
    return path.read_text(encoding="utf-8").splitlines()


def escape_cpp_string(text: str) -> str:
    """Escapa una cadena UTF-8 como literal de cadena C++17 seguro."""
    chunks: list[str] = []
    for ch in text:
        code = ord(ch)
        if ch == "\\":
            chunks.append("\\\\")
        elif ch == '"':
            chunks.append('\\"')
        elif ch == "\t":
            chunks.append("\\t")
        elif code < 0x20 or code == 0x7F:
            chunks.append(f"\\x{code:02x}")
        else:
            chunks.append(ch)
    return "".join(chunks)


def render_header(logo_lines: list[str], title_lines: list[str]) -> str:
    """Construye el contenido de la cabecera C++17 con los arreglos de arte."""
    max_logo_columns = max((len(line) for line in logo_lines), default=0)

    if logo_lines:
        logo_entries = "\n".join(
            f'    {{"{escape_cpp_string(line)}", {len(line)}}},' for line in logo_lines
        )
    else:
        logo_entries = '    {"", 0},'

    if title_lines:
        title_entries = "\n".join(f'    "{escape_cpp_string(line)}",' for line in title_lines)
    else:
        title_entries = '    "",'

    return (
        "#pragma once\n"
        "\n"
        "// Archivo generado automáticamente por scripts/generate-fetch.py. No editar a mano.\n"
        "\n"
        "#include <cstddef>\n"
        "\n"
        "namespace minios::core::fetch_assets {\n"
        "\n"
        "struct FetchLine {\n"
        "    const char* text;\n"
        "    std::size_t columns;\n"
        "};\n"
        "\n"
        f"inline constexpr std::size_t kLogoMaxColumns = {max_logo_columns};\n"
        f"inline constexpr std::size_t kLogoLineCount = {len(logo_lines)};\n"
        "inline constexpr FetchLine kLogoLines[] = {\n"
        f"{logo_entries}\n"
        "};\n"
        "\n"
        f"inline constexpr std::size_t kTitleLineCount = {len(title_lines)};\n"
        "inline constexpr const char* kTitleLines[] = {\n"
        f"{title_entries}\n"
        "};\n"
        "\n"
        "} // namespace minios::core::fetch_assets\n"
    )


def write_if_changed(output: Path, content: str) -> None:
    """Escribe el archivo de salida solo si el contenido cambió."""
    output.parent.mkdir(parents=True, exist_ok=True)
    if output.is_file() and output.read_text(encoding="utf-8") == content:
        return
    output.write_text(content, encoding="utf-8")


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--fetch-dir", type=Path, default=ROOT / "fetch")
    parser.add_argument("--output", type=Path, required=True)
    args = parser.parse_args()

    logo_lines = read_lines(args.fetch_dir / "elefante.txt")
    title_lines = read_lines(args.fetch_dir / "texto.txt")
    header = render_header(logo_lines, title_lines)
    write_if_changed(args.output, header)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
