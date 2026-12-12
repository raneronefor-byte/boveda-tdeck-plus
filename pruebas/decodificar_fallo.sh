#!/usr/bin/env bash
# decodificar_fallo.sh — Traduce las direcciones que enseña el T-Deck tras un fallo
# a función, archivo y línea del código.
# Uso:  ./pruebas/decodificar_fallo.sh <huella> <dirección> [<dirección> ...]
#  ej.: ./pruebas/decodificar_fallo.sh 1a2b3c4d 0x42012345 0x42001234
# La huella son los 8 caracteres de "Firmware ..." en la pantalla del fallo.
set -e
cd "$(dirname "$0")/.."
if [ "$#" -lt 2 ]; then
    echo "Uso: $0 <huella> <dirección> [<dirección> ...]"
    exit 1
fi
HUELLA="$1"
shift
ELF=$(ls elf/firmware-*-"$HUELLA".elf 2>/dev/null | head -1)
if [ -z "$ELF" ]; then
    echo "No encuentro elf/firmware-*-$HUELLA.elf (¿se compiló en otra máquina o se borró?)"
    exit 1
fi
A2L="$HOME/.platformio/packages/toolchain-xtensa-esp32s3/bin/xtensa-esp32s3-elf-addr2line"
echo "Firmware: $ELF"
"$A2L" -pfiaC -e "$ELF" "$@"
