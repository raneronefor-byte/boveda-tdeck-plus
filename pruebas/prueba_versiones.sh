#!/usr/bin/env bash
# prueba_versiones.sh — Prueba en la Raspberry Pi que la versión de ahora abre los datos de TODAS las versiones
# publicadas y los convierte sin perder nada. Los datos FALSOS de cada versión están en
# pruebas/versiones/datos/ (los crea pruebas/versiones/generar.sh con el código de esa versión). Se prueba sobre
# una copia: los originales no se tocan. No hace falta el T-Deck.
set -e
cd "$(dirname "$0")/.."
OUT="$(mktemp -d)"
trap 'rm -rf "$OUT"' EXIT
g++ -std=gnu++17 -O1 -Wall -Wextra -Isrc -Ipruebas -Ipruebas/mbedtls_pi -Ilib/ArduinoJson/src \
    src/auth.cpp src/copia_antes.cpp src/basedatos.cpp src/memoria.cpp src/crypto.cpp src/boveda.cpp src/storage_seguro.cpp \
    src/utf8.cpp src/errores.cpp src/textos.cpp src/idioma.cpp src/utilidades.cpp src/palabras_es.cpp \
    src/palabras_en.cpp src/flujo.cpp pruebas/sustitutos_mbedtls.cpp pruebas/prueba_versiones.cpp \
    -lcrypto -o "$OUT/prueba"
args=()
for d in $(ls -d pruebas/versiones/datos/*/ | sort -V); do
    v="$(basename "$d")"
    mkdir -p "$OUT/$v"
    cp -a "$d/." "$OUT/$v/"
    args+=("$v" "$OUT/$v")
done
if [ ${#args[@]} -eq 0 ]; then
    echo "FALLA: no hay datos en pruebas/versiones/datos/ (bash pruebas/versiones/generar.sh)"
    exit 1
fi
"$OUT/prueba" "${args[@]}"
