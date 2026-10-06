#!/usr/bin/env python3
"""Analiza las unidades de las comprobaciones de contratos mediante la base de compilación."""

import argparse
import json
import subprocess
from pathlib import Path


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--build-dir", default="build")
    parser.add_argument("--linter", default="clang-tidy")
    args = parser.parse_args()
    root = Path(__file__).resolve().parent.parent
    build_dir = (root / args.build_dir).resolve()
    entries = json.loads((build_dir / "compile_commands.json").read_text())
    for entry in entries:
        result = subprocess.run(
            [args.linter, "-p", str(build_dir), "--warnings-as-errors=*", entry["file"]],
            cwd=root,
            check=False,
        )
        if result.returncode:
            return result.returncode
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
