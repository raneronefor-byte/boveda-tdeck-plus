#!/usr/bin/env bash
# prueba_textos.sh — Prueba en la Raspberry Pi los textos en español e inglés:
#  1. pruebas/prueba_textos.py: traducciones/textos.txt (los dos idiomas, huecos, símbolos, códigos) y que src/
#     no lleva textos para personas sin traducir;
#  2. src/textos.cpp y src/idioma.cpp, compilados aquí (pruebas/prueba_textos.cpp).
# Los huecos de cada printf con el texto de cada idioma los comprueba el compilador del T-Deck:
# pruebas/comprobar_huecos.py (necesita compile_commands.json; ver su explicación).
set -e
cd "$(dirname "$0")/.."
python3 -I traducciones/generar_textos.py
python3 -I pruebas/prueba_textos.py
OUT="$(mktemp -d)"
trap 'rm -rf "$OUT"' EXIT
g++ -std=gnu++17 -O1 -Wall -Wextra -Isrc src/textos.cpp src/idioma.cpp src/errores.cpp src/autoprueba_idioma.cpp pruebas/prueba_textos.cpp -o "$OUT/prueba"
"$OUT/prueba"
