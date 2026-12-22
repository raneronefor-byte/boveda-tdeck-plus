#!/usr/bin/env bash
# prueba_red.sh — Prueba en la Raspberry Pi lo que se calcula en la Fase 6 (src/net.cpp y los
# cambios de seguridad de src/auth.cpp): iconos del tiempo, coordenadas redondeadas a ~10 km, la
# respuesta de Open-Meteo, paquetes NTP, elegir solo redes autorizadas, zonas horarias, hora manual
# y contraseña / coacción / código de recuperación nuevos sobre una cabecera de prueba en la RAM.
# Son las mismas pruebas que Diagnóstico → «Wi-Fi, hora y tiempo» (src/autoprueba_net.cpp). Sin red.
set -e
cd "$(dirname "$0")/.."
OUT="$(mktemp -d)"
trap 'rm -rf "$OUT"' EXIT
g++ -std=gnu++17 -O1 -Wall -Wextra -Isrc -Ipruebas/mbedtls_pi -Ilib/ArduinoJson/src \
    src/net.cpp src/autoprueba_net.cpp src/auth.cpp src/copia_antes.cpp src/crypto.cpp src/boveda.cpp src/storage_seguro.cpp \
    src/utf8.cpp src/errores.cpp src/textos.cpp src/idioma.cpp src/memoria.cpp \
    pruebas/sustitutos_mbedtls.cpp pruebas/prueba_red.cpp -lcrypto -o "$OUT/prueba"
"$OUT/prueba"
