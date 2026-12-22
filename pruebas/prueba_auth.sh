#!/usr/bin/env bash
# prueba_auth.sh — Prueba en la Raspberry Pi la autenticación de la Fase 3 (src/auth.cpp):
# asistente, login, contador de fallos, retrasos, preguntas, recuperación, coacción,
# vinculación, cabecera manipulada y autodestrucción. No hace falta el T-Deck.
# Mismo código que el T-Deck; OpenSSL hace de mbedTLS (pruebas/mbedtls_pi/), la NVS está
# en memoria y la "tarjeta" es una carpeta temporal. Solo datos falsos.
set -e
cd "$(dirname "$0")/.."
OUT="$(mktemp -d)"
trap 'rm -rf "$OUT"' EXIT
mkdir -p "$OUT/tarjeta"
g++ -std=gnu++17 -O1 -Wall -Wextra -Isrc -Ipruebas/mbedtls_pi \
    src/auth.cpp src/copia_antes.cpp src/memoria.cpp src/crypto.cpp src/boveda.cpp src/storage_seguro.cpp src/utf8.cpp src/errores.cpp src/textos.cpp src/idioma.cpp \
    pruebas/sustitutos_mbedtls.cpp pruebas/prueba_auth.cpp -lcrypto -o "$OUT/prueba"
"$OUT/prueba" "$OUT/tarjeta"
