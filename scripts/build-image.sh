#!/bin/sh
set -eu
# TODO: Crear la imagen cuando existan el ELF y el loader del perfil acordado en ADR-004.
echo 'MiniOS: no se puede crear una imagen en la fase 0; faltan el ELF del kernel y el bootloader.' >&2
exit 1
