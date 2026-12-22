#!/usr/bin/env bash
# prueba_cripto.sh — Prueba en la Raspberry Pi la criptografía y el formato de la bóveda
# (src/crypto.cpp, boveda.cpp, storage_seguro.cpp y autoprueba.cpp). No hace falta el T-Deck.
# Las funciones de mbedTLS se sustituyen aquí por OpenSSL (ya instalado en la Pi; ver
# pruebas/mbedtls_pi/): así todos los vectores se comprueban contra otra implementación.
# En el T-Deck, Configuración → Diagnóstico repite los mismos vectores con su mbedTLS.
set -e
cd "$(dirname "$0")/.."
OUT="$(mktemp -d)"
trap 'rm -rf "$OUT"' EXIT
mkdir -p "$OUT/tarjeta"
g++ -std=gnu++17 -O1 -Wall -Wextra -Isrc -Ipruebas/mbedtls_pi \
    src/crypto.cpp src/memoria.cpp src/boveda.cpp src/storage_seguro.cpp src/autoprueba.cpp src/copia_antes.cpp src/errores.cpp src/textos.cpp src/idioma.cpp \
    pruebas/sustitutos_mbedtls.cpp pruebas/prueba_cripto.cpp -lcrypto -o "$OUT/prueba"
"$OUT/prueba" "$OUT/tarjeta"
