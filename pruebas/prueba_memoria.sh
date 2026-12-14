#!/usr/bin/env bash
# prueba_memoria.sh — Prueba en la Raspberry Pi la memoria que se borra al liberarse:
# src/lv_mem_seguro.c (LVGL: en la PSRAM desde la v0.4.3, con contadores) y src/memoria.cpp
# (base de datos). malloc/free se cambian
# por un montón con marcas de control delante y detrás de cada bloque, como el del ESP32
# (CONFIG_HEAP_POISONING_LIGHT): si algo escribe fuera de lo pedido, se detecta.
# No hace falta el T-Deck. (AddressSanitizer no funciona con el núcleo de esta Pi.)
set -e
cd "$(dirname "$0")/.."
OUT="$(mktemp -d)"
trap 'rm -rf "$OUT"' EXIT
MONTON="-DLVS_MALLOC_PSRAM=prueba_malloc_psram -DLVS_MALLOC_INTERNA=prueba_malloc_interna"
MONTON="$MONTON -DLVS_ES_PSRAM=prueba_es_psram -DLVS_FREE=prueba_free -DLVS_REALLOC=prueba_realloc"
MONTON="$MONTON -DMEM_MALLOC=prueba_malloc -DMEM_FREE=prueba_free -include pruebas/prueba_memoria_monton.h"
g++ -std=gnu++17 -O1 -Wall -Wextra -Isrc -Iinclude -Ipruebas/mbedtls_pi $MONTON \
    -x c++ src/lv_mem_seguro.c -x none src/memoria.cpp src/crypto.cpp src/errores.cpp src/textos.cpp src/idioma.cpp \
    pruebas/sustitutos_mbedtls.cpp pruebas/prueba_memoria.cpp -lcrypto -o "$OUT/prueba"
"$OUT/prueba"
