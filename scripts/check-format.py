#!/usr/bin/env python3
"""Formatea los archivos C++ del proyecto sin recorrer directorios generados."""

import argparse
import subprocess
from pathlib import Path


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--write", action="store_true")
    parser.add_argument("--formatter", default="clang-format")
    args = parser.parse_args()
    root = Path(__file__).resolve().parent.parent
    files = sorted(
        path
        for area in ("shared", "kernel", "boot", "user", "tests", "benchmarks")
        for path in (root / area).rglob("*")
        if path.suffix in (".hpp", ".cpp", ".h", ".c") and path.is_file()
    )
    options = ["-i"] if args.write else ["--dry-run", "--Werror"]
    for path in files:
        result = subprocess.run([args.formatter, *options, str(path)], cwd=root, check=False)
        if result.returncode:
            return result.returncode
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
