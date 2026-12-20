#!/usr/bin/env bash
# lvgl_pi.sh — Compila LVGL (la misma versión y el mismo lv_conf.h que el T-Deck) y las fuentes para las pruebas con
# pantallas en la Raspberry Pi. Se usa con «source»: deja en $DEF las opciones y en $OBJ la carpeta de los .o.
# La primera vez tarda un par de minutos; después solo recompila lo que cambió (.pio/prueba_lvgl_pi/).
OBJ=".pio/prueba_lvgl_pi"
mkdir -p "$OBJ"
DEF="-DLV_CONF_INCLUDE_SIMPLE -DLV_LVGL_H_INCLUDE_SIMPLE -Ipruebas/tp_pi -Iinclude -Ilib/lvgl -Isrc"
find lib/lvgl/src -name '*.c' > "$OBJ/lista.txt"
ls src/fuentes/font_es_*.c src/fuentes/font_iconos_*.c 2>/dev/null >> "$OBJ/lista.txt"
export DEF OBJ
# Cada .c a su .o (solo si cambió), de 3 en 3 (deja un núcleo libre para la Pi).
xargs -P 3 -I{} sh -c 'o="$OBJ/$(echo "{}" | tr / _).o"; if [ ! -f "$o" ] || [ "{}" -nt "$o" ] || [ include/lv_conf.h -nt "$o" ]; then nice -n 10 gcc -O1 -w $DEF -c "{}" -o "$o"; fi' < "$OBJ/lista.txt"
