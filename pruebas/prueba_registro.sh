#!/usr/bin/env bash
# prueba_registro.sh — Prueba en la Raspberry Pi el registro de diagnóstico de la microSD
# (src/registro.cpp) y los textos de los errores técnicos (src/errores.cpp). No hace falta el
# T-Deck: una carpeta temporal hace de tarjeta. Comprueba que numera los archivos, que solo
# escribe dentro de /boveda_diagnostico/ y que nunca pisa ni borra nada.
# (storage_seguro.cpp da la raíz de la tarjeta; OpenSSL hace de mbedTLS, como en las demás.)
set -e
cd "$(dirname "$0")/.."
OUT="$(mktemp -d)"
trap 'rm -rf "$OUT"' EXIT
mkdir -p "$OUT/tarjeta"
g++ -std=gnu++17 -O1 -Wall -Wextra -Isrc -Ipruebas/mbedtls_pi \
    src/registro.cpp src/errores.cpp src/textos.cpp src/idioma.cpp src/storage_seguro.cpp src/crypto.cpp src/memoria.cpp \
    pruebas/sustitutos_mbedtls.cpp pruebas/prueba_registro.cpp -lcrypto -o "$OUT/prueba"
"$OUT/prueba" "$OUT/tarjeta"
