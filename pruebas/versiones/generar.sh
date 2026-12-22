#!/usr/bin/env bash
# generar.sh — Crea (o vuelve a crear) los datos FALSOS de la prueba de versiones anteriores
# (pruebas/prueba_versiones.sh), uno por cada versión publicada, CON EL CÓDIGO DE ESA VERSIÓN (sacado de git).
# Quedan en pruebas/versiones/datos/<versión>/ y van en git: solo hace falta repetirlo al publicar una versión
# nueva (se añade aquí con su commit). Nada de esto es de nadie: ver datos_falsos.h.
# Uso: bash pruebas/versiones/generar.sh [versión]   (sin nada: todas)
#      bash pruebas/versiones/generar.sh --actual <carpeta>   (con el código de ahora, sin publicar: para probar el
#      lector con el formato de la versión en curso; no va a datos/)
set -e
cd "$(dirname "$0")/../.."
RAIZ="$PWD"
# versión  commit  (el commit de cada versión publicada, el que dio su .bin)
VERSIONES="
v0.7.7  391fcf0
v0.7.10 469f5f4
v0.7.11 6ff7d56
v0.7.12 cee7dda
v0.7.13 71db12f
v0.7.14 4fa6076
v0.7.15 0ac8a6a
v0.7.16 41cc3dd
v0.7.17 8663b57
"
TMP="$(mktemp -d)"
trap 'rm -rf "$TMP"' EXIT
ACTUAL=""
if [ "$1" = "--actual" ]; then
    [ -n "$2" ] || { echo "Uso: generar.sh --actual <carpeta>"; exit 1; }
    ACTUAL="$(mkdir -p "$2" && cd "$2" && pwd)"
    VERSIONES="actual -"
    set -- actual
fi
echo "$VERSIONES" | while read -r v c; do
    [ -z "$v" ] && continue
    [ -n "$1" ] && [ "$1" != "$v" ] && continue
    echo "== $v ($c)"
    d="$TMP/$v"
    mkdir -p "$d"
    if [ -n "$ACTUAL" ]; then cp -r src pruebas lib "$d/"
    else git archive "$c" src pruebas lib/ArduinoJson | tar -x -C "$d"; fi
    fuentes=""
    for f in auth basedatos memoria crypto boveda storage_seguro utf8 errores utilidades palabras_es \
             palabras_en textos idioma flujo rapidas copia_antes; do
        [ -f "$d/src/$f.cpp" ] && fuentes="$fuentes $d/src/$f.cpp"
    done
    g++ -std=gnu++17 -O1 -w -I"$d/src" -I"$d/pruebas/mbedtls_pi" -I"$d/lib/ArduinoJson/src" \
        -I"$RAIZ/pruebas/versiones" $fuentes "$d/pruebas/sustitutos_mbedtls.cpp" \
        "$RAIZ/pruebas/versiones/generar_datos.cpp" -lcrypto -o "$d/generar"
    sal="$RAIZ/pruebas/versiones/datos/$v"
    [ -n "$ACTUAL" ] && sal="$ACTUAL"
    rm -rf "$sal"
    mkdir -p "$sal"
    "$d/generar" "$sal"
done
echo "Hecho: pruebas/versiones/datos/"
