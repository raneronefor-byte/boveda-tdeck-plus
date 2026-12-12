#!/usr/bin/env bash
# compilar.sh — Compila la Bóveda en la Raspberry Pi.
# Usa 3 hilos (deja un núcleo libre) y prioridad baja (nice) para que la Pi siga ágil.
# Uso:  ./compilar.sh          (compila)
#       ./compilar.sh -t clean (limpia)
set -e
cd "$(dirname "$0")"

# PlatformIO instalado con get-platformio.py (entorno virtual en ~/.platformio).
export PATH="$HOME/.platformio/penv/bin:$PATH"
# Alternativa global para limitar hilos (PlatformIO Core reciente).
export PLATFORMIO_RUN_JOBS=3

# La página web de Transferir (Fase 7): web/*.html|js|css -> src/web_pagina.h (solo si cambian).
if ! python3 -I web/generar_web.py; then
    echo "No se pudo preparar la página web de Transferir (ver arriba): no se compila."
    exit 1
fi

# Letras (v0.5.1): todo símbolo de los textos tiene que estar en las fuentes, o en el T-Deck sale un
# rectángulo en su lugar. Si falta alguno no se compila. También rehace src/simbolos_usados.h, la
# lista que Diagnóstico vuelve a comprobar en el T-Deck.
if [ "$#" -eq 0 ]; then
    if ! python3 pruebas/prueba_fuentes.py --generar; then
        echo "Faltan letras en las fuentes (ver arriba): no se compila."
        exit 1
    fi
fi

nice -n 10 pio run -j 3 "$@"

BIN=".pio/build/tdeck-plus/firmware.bin"
ELF=".pio/build/tdeck-plus/firmware.elf"
if [ -f "$BIN" ] && [ "$#" -eq 0 ]; then
    # Copia del .elf de esta compilación: con él se traducen las direcciones que
    # enseña el T-Deck tras un fallo (pruebas/decodificar_fallo.sh).
    VER=$(grep -o 'BOVEDA_VERSION "[^"]*"' src/version.h | cut -d'"' -f2)
    HUELLA=$(sha256sum "$ELF" | cut -c1-8)
    mkdir -p elf
    cp "$ELF" "elf/firmware-v$VER-$HUELLA.elf"
    echo
    echo "Huella del firmware: $HUELLA (sale en Diagnóstico y tras un fallo)"
    echo "Firmware listo: $(pwd)/$BIN  ($(du -h "$BIN" | cut -f1))"
    echo "Cópialo a la microSD (o súbelo por la WebUI de M5Launcher) e instálalo desde Launcher."
fi
