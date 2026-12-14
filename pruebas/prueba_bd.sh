#!/usr/bin/env bash
# prueba_bd.sh — Prueba en la Raspberry Pi la base de datos de la Fase 4 (src/basedatos.cpp,
# src/memoria.cpp): JSON con ArduinoJson (la misma copia de lib/ que usa el T-Deck), orden
# alfabético en español, búsqueda sin tildes, contraseñas agrupadas por web y guardar/leer
# cifrado. No hace falta el T-Deck. OpenSSL hace de mbedTLS (pruebas/mbedtls_pi/) y la
# "tarjeta" es una carpeta temporal. Solo datos falsos.
set -e
cd "$(dirname "$0")/.."
OUT="$(mktemp -d)"
trap 'rm -rf "$OUT"' EXIT
mkdir -p "$OUT/tarjeta"
g++ -std=gnu++17 -O1 -Wall -Wextra -Isrc -Ipruebas/mbedtls_pi -Ilib/ArduinoJson/src \
    src/basedatos.cpp src/memoria.cpp src/crypto.cpp src/boveda.cpp src/storage_seguro.cpp src/utf8.cpp src/errores.cpp src/textos.cpp src/idioma.cpp \
    src/utilidades.cpp src/palabras_es.cpp src/palabras_en.cpp \
    pruebas/sustitutos_mbedtls.cpp pruebas/prueba_bd.cpp -lcrypto -o "$OUT/prueba"
"$OUT/prueba" "$OUT/tarjeta"
