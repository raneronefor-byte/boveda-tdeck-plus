#!/usr/bin/env bash
# prueba_grabadora.sh — Prueba en la Raspberry Pi lo de la Grabadora de voz que no necesita el T-Deck
# (src/flujo.cpp, grabadora.cpp y el borrado seguro de storage_seguro.cpp): el cifrado en flujo de la sección 7.3
# con audio FALSO, la recuperación tras un corte de luz, la cabecera .wav, los límites, la mezcla, el volumen y el
# anillo. Son las mismas pruebas que Diagnóstico → «Grabadora» hace en el T-Deck (src/autoprueba_grab.cpp).
set -e
cd "$(dirname "$0")/.."
OUT="$(mktemp -d)"
trap 'rm -rf "$OUT"' EXIT
mkdir -p "$OUT/tarjeta"
g++ -std=gnu++17 -O1 -Wall -Wextra -Isrc -Ipruebas/mbedtls_pi -Ilib/ArduinoJson/src \
    src/flujo.cpp src/rapidas.cpp src/grabadora.cpp src/grabadora_wav.cpp src/autoprueba_grab.cpp src/crypto.cpp src/boveda.cpp src/storage_seguro.cpp \
    src/basedatos.cpp src/memoria.cpp src/utf8.cpp src/errores.cpp src/textos.cpp src/idioma.cpp src/utilidades.cpp src/palabras_es.cpp src/palabras_en.cpp \
    pruebas/sustitutos_mbedtls.cpp pruebas/prueba_grabadora.cpp -lcrypto -o "$OUT/prueba"
"$OUT/prueba" "$OUT/tarjeta"
