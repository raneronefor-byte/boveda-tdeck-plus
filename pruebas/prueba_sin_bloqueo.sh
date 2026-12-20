#!/usr/bin/env bash
# prueba_sin_bloqueo.sh — Prueba en la Raspberry Pi las reglas de «Utilidades sin bloqueo» (V7): qué se abre sin
# contraseña con la bóveda cerrada por detrás, cuándo se cierra así, a dónde se va y se vuelve, la opción guardada
# en la bóveda y el historial de la calculadora en memoria (src/autoprueba_sb.cpp y src/sin_bloqueo.cpp).
# Comprueba además, en el código, que solo el bloqueo automático marca «por tiempo» y que bloquear a mano no.
# No hace falta el T-Deck.
set -e
cd "$(dirname "$0")/.."
OUT="$(mktemp -d)"
trap 'rm -rf "$OUT"' EXIT
DEF="-DLV_CONF_INCLUDE_SIMPLE -DLV_LVGL_H_INCLUDE_SIMPLE -Ipruebas/tp_pi -Iinclude -Ilib/lvgl"
g++ -std=gnu++17 -O1 -Wall -Wextra $DEF -Isrc -Ipruebas/mbedtls_pi -Ilib/ArduinoJson/src \
    src/autoprueba_sb.cpp src/sin_bloqueo.cpp src/basedatos.cpp src/memoria.cpp src/crypto.cpp src/utf8.cpp \
    src/errores.cpp src/textos.cpp src/idioma.cpp src/utilidades.cpp src/palabras_es.cpp src/palabras_en.cpp \
    pruebas/sustitutos_mbedtls.cpp pruebas/prueba_sin_bloqueo.cpp -lcrypto -o "$OUT/prueba"
FALLOS=0
"$OUT/prueba" || FALLOS=1

echo
echo "En el código"
MAL=0
bien() { echo "  OK   $1"; }
mal() { echo "  MAL  $1"; MAL=$((MAL + 1)); }
if [ "$(grep -c 's_sb |= SB_POR_TIEMPO;' src/ui_auth.cpp)" -eq 1 ]; then
    bien "Solo el bloqueo automático marca «por tiempo» (ui_auth.cpp)"
else mal "«por tiempo» se marca en más de un sitio (o en ninguno) en ui_auth.cpp"; fi
if grep -q 's_sb &= (uint8_t)~SB_POR_TIEMPO;   // (el automático lo vuelve a marcar' src/ui_auth.cpp; then
    bien "Cualquier otro bloqueo (a mano, por fallos) quita «por tiempo»: se bloquea todo"
else mal "ui_auth_bloquear ya no quita «por tiempo»"; fi
if grep -q 'sb_cerrar_por_detras((s_sb & SB_POR_TIEMPO) != 0, ui_bd_util_libre(), actual)' src/ui_auth.cpp; then
    bien "El bloqueo decide con las reglas de sin_bloqueo.cpp"
else mal "bloquear_ya ya no usa sb_cerrar_por_detras"; fi
if grep -q 'sb_pantalla_libre(id)' src/ui.cpp; then
    bien "Cambiar de pantalla con la bóveda cerrada usa las mismas reglas (ui.cpp)"
else mal "mostrar() ya no usa sb_pantalla_libre"; fi
[ "$MAL" -eq 0 ] || FALLOS=1

echo
if [ "$FALLOS" -eq 0 ]; then echo "UTILIDADES SIN BLOQUEO: TODO BIEN"; else echo "UTILIDADES SIN BLOQUEO: HAY FALLOS"; exit 1; fi
