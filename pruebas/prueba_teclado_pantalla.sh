#!/usr/bin/env bash
# prueba_teclado_pantalla.sh — Prueba en la Raspberry Pi el teclado en pantalla (src/ui_teclado_pantalla.cpp) con
# LVGL DE VERDAD (la misma versión y el mismo lv_conf.h que el T-Deck) sobre una pantalla de mentira de 320 x 240:
#  - las mismas pruebas que Diagnóstico → «Teclado en pantalla» (src/autoprueba_tp.cpp);
#  - y además, con un «dedo» de mentira: tocar el icono, tocar teclas (con la burbuja dibujándose), mantener ⌫,
#    deslizar fuera de una tecla, tocar fuera del teclado y que en las contraseñas no se dibuja la burbuja.
# Con «--fotos CARPETA» guarda además fotos (PNG) de la pantalla con cada capa, para mirarlas.
# La primera vez compila LVGL entero (un par de minutos); después lo reutiliza (.pio/prueba_lvgl_pi/).
set -e
cd "$(dirname "$0")/.."
FOTOS=""
if [ "$1" = "--fotos" ]; then FOTOS="$(realpath -m "$2")"; mkdir -p "$FOTOS"; fi
OBJ=".pio/prueba_lvgl_pi"
mkdir -p "$OBJ"
DEF="-DLV_CONF_INCLUDE_SIMPLE -DLV_LVGL_H_INCLUDE_SIMPLE -Ipruebas/tp_pi -Iinclude -Ilib/lvgl -Isrc"
# LVGL y las fuentes, cada .c a su .o (solo si cambió), de 3 en 3 (deja un núcleo libre para la Pi).
find lib/lvgl/src -name '*.c' > "$OBJ/lista.txt"
ls src/fuentes/font_es_*.c >> "$OBJ/lista.txt"
export DEF OBJ
xargs -P 3 -I{} sh -c 'o="$OBJ/$(echo "{}" | tr / _).o"; if [ ! -f "$o" ] || [ "{}" -nt "$o" ] || [ include/lv_conf.h -nt "$o" ]; then nice -n 10 gcc -O1 -w $DEF -c "{}" -o "$o"; fi' < "$OBJ/lista.txt"
OUT="$(mktemp -d)"
trap 'rm -rf "$OUT"' EXIT
nice -n 10 g++ -std=gnu++17 -O1 -g -Wall -Wextra $DEF \
    src/ui_teclado_pantalla.cpp src/autoprueba_tp.cpp src/utf8.cpp src/textos.cpp src/idioma.cpp pruebas/prueba_teclado_pantalla.cpp \
    "$OBJ"/*.o -o "$OUT/prueba"
"$OUT/prueba" "$FOTOS"
if [ -n "$FOTOS" ]; then
    python3 -I - "$FOTOS" <<'PY'
import sys, glob, os
from PIL import Image
for p in glob.glob(os.path.join(sys.argv[1], '*.ppm')):
    Image.open(p).resize((640, 480), Image.NEAREST).save(p[:-4] + '.png')
    os.remove(p)
PY
    echo "Fotos en $FOTOS"
fi
