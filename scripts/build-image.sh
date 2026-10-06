#!/bin/sh
set -eu
# La carpeta EFI es un artefacto de desarrollo; QEMU genera su vista FAT.
script_dir=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
exec python3 "$script_dir/prepare_image.py" "$@"
