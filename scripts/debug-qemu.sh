#!/bin/sh
set -eu
# TODO: Iniciar QEMU pausado para GDB cuando haya imagen arrancable y símbolos.
echo 'MiniOS: no se puede depurar en la fase 0; faltan una imagen arrancable y símbolos del kernel.' >&2
exit 1
