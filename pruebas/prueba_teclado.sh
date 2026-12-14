#!/usr/bin/env bash
# prueba_teclado.sh — Compila y ejecuta en la Raspberry Pi la prueba de la lógica
# del teclado (src/teclado.cpp) con pulsaciones simuladas. No hace falta el T-Deck.
set -e
cd "$(dirname "$0")/.."
OUT="$(mktemp -d)"
trap 'rm -rf "$OUT"' EXIT
g++ -std=gnu++17 -O1 -Wall -Wno-unused-function -Isrc src/teclado.cpp src/textos.cpp src/idioma.cpp pruebas/prueba_teclado.cpp -o "$OUT/prueba"
"$OUT/prueba"
