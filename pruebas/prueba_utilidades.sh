#!/usr/bin/env bash
# prueba_utilidades.sh — Prueba en la Raspberry Pi los cálculos de las Utilidades de la Fase 5
# (src/utilidades.cpp: calculadora, calendario y festivos, distancias, generador de contraseñas y
# frases, TOTP, cronómetro y temporizador, sol, batería, dados y moneda). No hace falta el T-Deck.
# Son las mismas pruebas que Diagnóstico → «Utilidades» hace en el T-Deck (src/autoprueba_util.cpp).
set -e
cd "$(dirname "$0")/.."
OUT="$(mktemp -d)"
trap 'rm -rf "$OUT"' EXIT
g++ -std=gnu++17 -O1 -Wall -Wextra -Isrc -Ipruebas/mbedtls_pi \
    src/utilidades.cpp src/bateria.cpp src/memoria.cpp src/palabras_es.cpp src/palabras_en.cpp src/autoprueba_util.cpp src/crypto.cpp src/errores.cpp src/textos.cpp src/idioma.cpp \
    pruebas/sustitutos_mbedtls.cpp pruebas/prueba_utilidades.cpp -lcrypto -o "$OUT/prueba"
"$OUT/prueba"
