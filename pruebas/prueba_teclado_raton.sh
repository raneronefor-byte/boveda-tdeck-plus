#!/usr/bin/env bash
# prueba_teclado_raton.sh — Prueba en la Raspberry Pi la lógica de «Teclado y ratón» (V6): teclas, modificadores
# de una vez, ratón con aceleración, clic, arrastrar, «Clic derecho», «Desplazar» y soltar todo, con un ordenador
# de mentira (src/autoprueba_tr.cpp: las mismas pruebas que Diagnóstico → «Teclado y ratón» en el T-Deck).
# Comprueba además que el envío «libre» (con Intro) solo existe en usb_hid_esp.cpp y solo con la pantalla abierta.
# Además compila la pantalla de verdad con LVGL de verdad y recorre el arranque (prueba_teclado_raton_pantalla.cpp).
# No hace falta el T-Deck ni el cable: nada se escribe en ningún ordenador de verdad.
set -e
cd "$(dirname "$0")/.."
OUT="$(mktemp -d)"
trap 'rm -rf "$OUT"' EXIT
g++ -std=gnu++17 -O1 -Wall -Wextra -Isrc -Ipruebas/mbedtls_pi \
    src/teclado_raton.cpp src/autoprueba_tr.cpp src/teclado_usb.cpp src/memoria.cpp src/utf8.cpp src/crypto.cpp \
    src/errores.cpp src/textos.cpp src/idioma.cpp pruebas/sustitutos_mbedtls.cpp pruebas/prueba_teclado_raton.cpp \
    -lcrypto -o "$OUT/prueba"
FALLOS=0
"$OUT/prueba" || FALLOS=1

echo
echo "El envío libre (con Intro) solo con «Teclado y ratón» abierto"
MAL=0
bien() { echo "  OK   $1"; }
mal() { echo "  MAL  $1"; MAL=$((MAL + 1)); }
if grep -q 'if (!s_libre) return false;' src/usb_hid_esp.cpp && [ "$(grep -c 'if (!s_libre) return false;' src/usb_hid_esp.cpp)" -ge 2 ]; then
    bien "El teclado y el ratón libres no envían nada si la pantalla no está abierta (usb_hid_esp.cpp)"
else mal "Falta en src/usb_hid_esp.cpp la comprobación de s_libre en el teclado o en el ratón libres"; fi
USOS="$(grep -rn 'usb_hid_libre(true);' src/ | grep -v '^src/ui_teclado_raton.cpp' || true)"
if [ -z "$USOS" ]; then bien "Solo la pantalla de «Teclado y ratón» enciende el envío libre"
else mal "Alguien más enciende el envío libre:"; echo "$USOS" | sed 's/^/         /'; fi
if grep -q 'else if (tecla == HIDT_INTRO || tecla == HIDT_INTRO_N || mod == TU_INTRO_TXT) return false;' src/usb_hid_esp.cpp; then
    bien "El envío de siempre (contraseñas, Generador, .txt) sigue sin pulsar Intro"
else mal "El envío de siempre ya no rechaza Intro (usb_hid_esp.cpp)"; fi
[ "$MAL" -eq 0 ] || FALLOS=1

# La pantalla de verdad (src/ui_teclado_raton.cpp) con LVGL de verdad: el arranque, rehacer, abrir, bloquear y las
# pruebas del aparato. La memoria nueva sale con basura, como en el T-Deck (así se colgaba la v0.7.15 al arrancar).
echo
source pruebas/lvgl_pi.sh   # LVGL y las fuentes ($DEF, $OBJ)
nice -n 10 g++ -std=gnu++17 -O1 -g -Wall -Wextra $DEF -Ipruebas/mbedtls_pi \
    -DMEM_MALLOC=prueba_basura_malloc -DMEM_FREE=free -include pruebas/tp_pi/basura.h \
    src/ui_teclado_raton.cpp src/teclado_raton.cpp src/autoprueba_tr.cpp src/teclado_usb.cpp src/memoria.cpp \
    src/utf8.cpp src/crypto.cpp src/errores.cpp src/textos.cpp src/idioma.cpp pruebas/sustitutos_mbedtls.cpp \
    pruebas/prueba_teclado_raton_pantalla.cpp "$OBJ"/*.o -lcrypto -o "$OUT/pantalla"
"$OUT/pantalla" || FALLOS=1

echo
if [ "$FALLOS" -eq 0 ]; then echo "TECLADO Y RATÓN: TODO BIEN"; else echo "TECLADO Y RATÓN: HAY FALLOS"; exit 1; fi
