#!/usr/bin/env bash
# generar_fuentes.sh — Genera las fuentes LVGL con caracteres españoles.
# Las Montserrat integradas en LVGL solo traen ASCII: estas añaden
# á é í ó ú ü ñ Á É Í Ó Ú Ü Ñ ¿ ¡ ° € … (todo Latin-1) y los iconos LV_SYMBOL_*.
#
# Requisitos (sin sudo):
#   Node.js en ~/.local/opt/node   y   lv_font_conv@1.5.2 en ~/.local/opt/lv_font_conv
# Uso:  ./fuentes/generar_fuentes.sh      -> escribe src/fuentes/*.c
set -e
cd "$(dirname "$0")/.."
export PATH="$HOME/.local/opt/node/bin:$PATH"
CONV="$HOME/.local/opt/lv_font_conv/node_modules/.bin/lv_font_conv"
TXT="fuentes/origen/Montserrat-Medium.ttf"
ICO="fuentes/origen/FontAwesome5-Solid+Brands+Regular.woff"
OUT="src/fuentes"
mkdir -p "$OUT"

# Texto: ASCII + Latin-1 (tildes, ñ, ¿, ¡, °, ×, ÷, ²...) + • … € y flechas ← ↑ → ↓
# + los de la calculadora (Fase 5): π – — − √ ∞ ≈ ≠ ≤ ≥
# Si un texto usa un símbolo que no está aquí, LVGL dibuja un rectángulo: pruebas/prueba_fuentes.py
# (lo ejecuta compilar.sh) lo detecta y no deja compilar.
RANGO_TXT="0x20-0x7E,0xA0-0xFF,0x3C0,0x2013,0x2014,0x2022,0x2026,0x20AC,0x2190-0x2193,0x2212,0x221A,0x221E,0x2248,0x2260,0x2264,0x2265"
# Los mismos iconos que las fuentes integradas de LVGL (LV_SYMBOL_*)
SIMBOLOS_LV="61441,61448,61451,61452,61453,61457,61459,61461,61465,61468,61473,61478,61479,61480,61502,61507,61512,61515,61516,61517,61521,61522,61523,61524,61543,61544,61550,61552,61553,61556,61559,61560,61561,61563,61587,61589,61636,61637,61639,61641,61664,61671,61674,61683,61724,61732,61787,61931,62016,62017,62018,62019,62020,62087,62099,62212,62189,62810,63426,63650"

texto() { # tamaño nombre
    "$CONV" --no-compress --no-prefilter --bpp 4 --size "$1" \
        --font "$TXT" -r "$RANGO_TXT" \
        --font "$ICO" -r "$SIMBOLOS_LV" \
        --format lvgl --lv-include lvgl.h --force-fast-kern-format -o "$OUT/$2.c"
}

texto 12 font_es_12
texto 14 font_es_14
texto 18 font_es_18
texto 22 font_es_22

# Reloj grande: solo cifras, ':' y '-'
"$CONV" --no-compress --no-prefilter --bpp 4 --size 56 \
    --font "$TXT" -r "0x20,0x2D,0x30-0x3A" \
    --format lvgl --lv-include lvgl.h -o "$OUT/font_reloj_56.c"

# Iconos grandes (FontAwesome 5 Solid) para el menú y el tiempo:
#  f249 nota  f084 llave  f013 engranaje  f287 usb  f185 sol  f6c4 sol/nubes
#  f73d lluvia  f0c2 nube  f7bf satélite  f023 candado  f11c teclado  f245 puntero
#  f3c5 marcador de mapa  f7c0 tarjeta SD  f552 caja de herramientas (Utilidades)
#  f071 triángulo de aviso  f059 interrogación (preguntas de seguridad)
#  Utilidades (Fase 5): f1ec calculadora  f073 calendario  f0d0 varita (generador)
#  f3ed escudo (códigos TOTP)  f2f2 cronómetro  f240 batería  f522 dados  f0eb bombilla (linterna)
#  Transferir (Fase 7): f362 flechas de ida y vuelta (exchange-alt)
#  Grabadora (0.7.8): f130 micrófono
ICONOS="0xF249,0xF084,0xF013,0xF287,0xF185,0xF6C4,0xF73D,0xF0C2,0xF7BF,0xF023,0xF11C,0xF245,0xF3C5,0xF7C2,0xF552,0xF071,0xF059,0xF1EC,0xF073,0xF0D0,0xF3ED,0xF2F2,0xF240,0xF522,0xF0EB,0xF362,0xF130"
"$CONV" --no-compress --no-prefilter --bpp 4 --size 26 \
    --font "$ICO" -r "$ICONOS" \
    --format lvgl --lv-include lvgl.h -o "$OUT/font_iconos_26.c"
# (y la caja de herramientas grande para el botón central "Utilidades")
"$CONV" --no-compress --no-prefilter --bpp 4 --size 40 \
    --font "$ICO" -r "0xF185,0xF6C4,0xF73D,0xF0C2,0xF552" \
    --format lvgl --lv-include lvgl.h -o "$OUT/font_tiempo_40.c"

echo "Fuentes generadas en $OUT/"
