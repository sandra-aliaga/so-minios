#!/bin/sh
set -eu
# Compila el loader UEFI propio a una aplicación PE/COFF. El toolchain elegido
# está en docs/decisions/ADR-015-custom-loader-toolchain.md y su instalación en
# docs/SETUP.md. No toca la compilación del kernel ni sus scripts.

script_dir=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
root=$(CDPATH= cd -- "$script_dir/../.." && pwd)
build_dir="$root/build/custom"

while [ $# -gt 0 ]; do
    case "$1" in
    --build-dir)
        build_dir="$2"
        shift 2
        ;;
    *)
        echo "uso: build.sh [--build-dir ruta]" >&2
        exit 2
        ;;
    esac
done

CC=${CC:-clang}
LLD=${LLD:-ld.lld}
command -v "$CC" >/dev/null 2>&1 || {
    echo "Falta $CC. Instalar con: sudo apt install clang lld" >&2
    exit 1
}
command -v "$LLD" >/dev/null 2>&1 || {
    echo "Falta $LLD. Instalar con: sudo apt install clang lld" >&2
    exit 1
}

mkdir -p "$build_dir"
objects=""
for source in "$script_dir"/src/*.c; do
    object="$build_dir/$(basename "$source" .c).o"
    "$CC" -target x86_64-unknown-windows -ffreestanding -fno-stack-protector -fshort-wchar \
        -mno-red-zone -mno-stack-arg-probe -O1 -Wall -Wextra -Wpedantic -std=c17 \
        -I "$script_dir/include" -c "$source" -o "$object"
    objects="$objects $object"
done

# shellcheck disable=SC2086
"$LLD" -flavor link /subsystem:efi_application /entry:efi_main /nodefaultlib \
    "/out:$build_dir/BOOTX64.EFI" $objects

echo "Loader generado: $build_dir/BOOTX64.EFI"
