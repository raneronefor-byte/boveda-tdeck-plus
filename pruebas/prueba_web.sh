#!/usr/bin/env bash
# prueba_web.sh — Prueba en la Raspberry Pi lo que se calcula en Transferir por la web (Fase 7):
# red, clave del Wi-Fi y contraseña web al azar, los dos códigos QR, base64, sesión de 5 min, tiempos
# del punto de acceso, la API de notas, contraseñas y archivos (con «deshacer»), el CSV de Google y la
# base de datos versión 4, «entrar» (contraseña y código QR) y que la página no guarda nada en el
# navegador (autocompletado desactivado, sin almacenamiento ni código en línea). Son las mismas pruebas que Diagnóstico → «Transferir» (src/autoprueba_web.cpp).
# Sin red ni tarjeta: solo datos falsos en la RAM.
set -e
cd "$(dirname "$0")/.."
OUT="$(mktemp -d)"
trap 'rm -rf "$OUT"' EXIT
g++ -std=gnu++17 -O1 -Wall -Wextra -Isrc -Ipruebas/mbedtls_pi -Ilib/ArduinoJson/src \
    src/web.cpp src/web_pagina.cpp src/csv_import.cpp src/autoprueba_web.cpp src/basedatos.cpp src/memoria.cpp src/crypto.cpp \
    src/utf8.cpp src/errores.cpp src/textos.cpp src/idioma.cpp src/utilidades.cpp src/palabras_es.cpp src/palabras_en.cpp \
    pruebas/sustitutos_mbedtls.cpp pruebas/prueba_web.cpp -lcrypto -o "$OUT/prueba"
"$OUT/prueba"
