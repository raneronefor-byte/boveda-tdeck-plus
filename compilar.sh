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
# El .bin sin rutas con el usuario de la Pi (el framework de Arduino mete alguna con __FILE__): así el .bin de
# binarios/V… es el mismo que se publica. platformio.ini no se toca.
case " ${PLATFORMIO_BUILD_FLAGS:-} " in
    *" -fmacro-prefix-map=$HOME="*) ;;
    *) export PLATFORMIO_BUILD_FLAGS="${PLATFORMIO_BUILD_FLAGS:+$PLATFORMIO_BUILD_FLAGS }-fmacro-prefix-map=$HOME=~" ;;
esac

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
    # Copia con el nombre de la versión (así en Launcher se ve cuál es), cada
    # versión en su carpeta: binarios/V1, V2, V3… Si esta versión ya tiene
    # carpeta (se vuelve a compilar), se reemplaza allí; si es nueva, va en la V siguiente. Las de antes de las
    # carpetas están en binarios/antiguos/.
    mkdir -p binarios
    DESTINO=""
    ULTIMA=0
    for d in binarios/V*/; do
        [ -d "$d" ] || continue
        n="${d#binarios/V}"
        n="${n%/}"
        case "$n" in '' | *[!0-9]*) continue ;; esac
        n=$((10#$n))
        if [ "$n" -gt "$ULTIMA" ]; then ULTIMA=$n; fi
        if [ -f "${d}boveda-v$VER.bin" ]; then DESTINO="${d%/}"; fi
    done
    if [ -z "$DESTINO" ]; then
        n=$((ULTIMA + 1))
        while [ -e "binarios/V$n" ]; do n=$((n + 1)); done   # (un archivo suelto con ese nombre: la siguiente)
        DESTINO="binarios/V$n"
        mkdir -p "$DESTINO"
    fi
    cp "$BIN" "$DESTINO/boveda-v$VER.bin"
    # Huella del código con el que se ha compilado (lo que git guardaría de las carpetas del firmware): publicar.sh
    # solo publica este .bin si es igual que la del último commit. Sin git (p. ej. bajado en .zip), no se apunta.
    if git rev-parse --git-dir >/dev/null 2>&1; then
        git ls-files -z -co --exclude-standard -- src include lib boards fuentes web platformio.ini particiones.csv \
            compilar.sh | LC_ALL=C sort -z | xargs -0 sha256sum | sha256sum | cut -c1-16 > "$DESTINO/.huella_codigo"
    fi
    # Fallos conocidos de esta versión: hasta que se prueba en el T-Deck, pendiente.
    FALLOS="$DESTINO/FALLOS_CONOCIDOS.md"
    if [ ! -f "$FALLOS" ]; then
        printf '# Fallos conocidos — Bóveda v%s\n\nHuella: %s\nProbarlo todo: pendiente\n\nPendiente de probar en el T-Deck.\n' \
            "$VER" "$HUELLA" > "$FALLOS"
    elif ! grep -q "^Huella: $HUELLA\$" "$FALLOS"; then
        echo
        echo "Ojo: $FALLOS es de otra compilación (no dice «Huella: $HUELLA»): ponlo al día tras probar esta."
    fi
    echo
    echo "Huella del firmware: $HUELLA (sale en Diagnóstico y tras un fallo)"
    echo "Firmware listo: $(pwd)/$DESTINO/boveda-v$VER.bin  ($(du -h "$BIN" | cut -f1))"
    echo "  (es el mismo que $BIN)"
    echo "Cópialo a la microSD (o súbelo por la WebUI de M5Launcher) e instálalo desde Launcher."
fi
