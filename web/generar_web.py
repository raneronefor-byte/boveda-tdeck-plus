#!/usr/bin/env python3
# generar_web.py — Mete la página de Transferir (web/index.html, web/app.js y web/estilo.css) en
# src/web_pagina.h como bytes. Lo ejecuta compilar.sh antes de compilar (solo reescribe el .h si cambia).
# Van como bytes y no como textos entre comillas: sus letras las dibuja el navegador, no el T-Deck (así la
# prueba de las fuentes de la pantalla, pruebas/prueba_fuentes.py, no las confunde con las suyas).
import os
import sys

RAIZ = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), ".."))
SALIDA = os.path.join(RAIZ, "src", "web_pagina.h")
ARCHIVOS = [("WEB_INDEX", "index.html"), ("WEB_APP", "app.js"), ("WEB_ESTILO", "estilo.css")]


def main():
    lineas = [
        "// web_pagina.h — GENERADO por web/generar_web.py (lo ejecuta compilar.sh): no lo edites.",
        "// La página de Transferir: edita web/index.html, web/app.js y web/estilo.css.",
        "#pragma once",
        "#include <stddef.h>",
        "#include <stdint.h>",
    ]
    for nombre, archivo in ARCHIVOS:
        with open(os.path.join(RAIZ, "web", archivo), "rb") as f:
            datos = f.read()
        try:
            datos.decode("utf-8")
        except UnicodeDecodeError as e:
            sys.exit("web/%s no es UTF-8: %s" % (archivo, e))
        lineas.append("")
        lineas.append("// web/%s (%d bytes)" % (archivo, len(datos)))
        lineas.append("static const uint8_t %s[] = {" % nombre)
        for i in range(0, len(datos), 20):
            lineas.append("    " + " ".join("0x%02x," % b for b in datos[i:i + 20]))
        lineas.append("};")
        lineas.append("static const size_t %s_N = %d;" % (nombre, len(datos)))
    texto = "\n".join(lineas) + "\n"
    viejo = None
    if os.path.exists(SALIDA):
        with open(SALIDA, encoding="utf-8") as f:
            viejo = f.read()
    if viejo != texto:
        with open(SALIDA, "w", encoding="utf-8") as f:
            f.write(texto)
        print("src/web_pagina.h rehecho")


if __name__ == "__main__":
    main()
