#!/usr/bin/env bash
# prueba_lector.sh — Prueba en la Raspberry Pi el lector para el ordenador (lector/lector_boveda.py) con las
# bóvedas FALSAS de cada versión publicada (pruebas/versiones/datos/). No hace falta el T-Deck.
set -e
cd "$(dirname "$0")/.."
# Además, una bóveda falsa hecha con el código de ahora (la versión en curso, aún sin datos en datos/).
ACTUAL="$(mktemp -d)"
trap 'rm -rf "$ACTUAL"' EXIT
bash pruebas/versiones/generar.sh --actual "$ACTUAL" >/dev/null
BOVEDA_ACTUAL="$ACTUAL" python3 -I -B pruebas/prueba_lector.py
# La ventana, en una pantalla invisible (si hay xvfb-run; si no, se avisa y se salta).
if command -v xvfb-run >/dev/null; then
    xvfb-run -a python3 -I -B pruebas/prueba_lector_ventana.py
else
    echo "AVISO: sin xvfb-run no se prueba la ventana (falta el paquete xvfb)"
fi
