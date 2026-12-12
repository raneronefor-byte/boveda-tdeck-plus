#!/usr/bin/env bash
# prueba_utf8.sh — Compila y ejecuta en la Raspberry Pi la prueba de texto UTF-8
# con el código real de LVGL (no hace falta el T-Deck).
set -e
cd "$(dirname "$0")/.."
OUT="$(mktemp -d)"
trap 'rm -rf "$OUT"' EXIT
INC="-Ilib/lvgl/src -Ilib/lvgl -Iinclude -DLV_CONF_INCLUDE_SIMPLE -DLV_LVGL_H_INCLUDE_SIMPLE"
gcc -O1 -w $INC -c lib/lvgl/src/misc/lv_txt.c -o "$OUT/lv_txt.o"
g++ -O1 -w $INC -c src/utf8.cpp -o "$OUT/utf8.o"
g++ -O1 -w $INC -c pruebas/prueba_utf8.cpp -o "$OUT/prueba.o"
gcc -O1 -w -c pruebas/sustitutos_lvgl.c -o "$OUT/sustitutos.o"
g++ "$OUT/prueba.o" "$OUT/utf8.o" "$OUT/lv_txt.o" "$OUT/sustitutos.o" -o "$OUT/prueba"
"$OUT/prueba"
